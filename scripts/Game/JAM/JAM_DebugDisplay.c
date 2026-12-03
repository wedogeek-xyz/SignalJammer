//------------------------------------------------------------------------------------------------
//! Fenetre de debug : intensite du brouillage de chaque type de signal a la position du joueur
//! local, sources, portee de ses radios. Active tant qu'au moins un brouilleur a l'attribut
//! « Fenetre de debug » coche (reglable par le GM).
//! Widgets crees par script (pas de DbgUI : DbgUI ne s'affiche pas dans la version publique du jeu).
//! Chaque changement d'intensite est aussi ecrit dans le journal du client ([JAM] Debug ...).
class JAM_DebugDisplay
{
	protected static ref JAM_DebugDisplay s_Instance;
	protected static int s_iUsers;

	static const int REFRESH_MS = 250;
	static const int MAX_LINES = 20;
	static const int LINE_HEIGHT = 22;
	static const int FONT_SIZE = 18;
	static const float POS_X = 20;
	static const float POS_Y = 120;
	static const ResourceName FONT = "{3E7733BAC8C831F6}UI/Fonts/RobotoCondensed/RobotoCondensed_Regular.fnt";

	protected Widget m_wRoot;
	protected ref array<TextWidget> m_aLineWidgets = {};
	protected ref array<string> m_aLines = {};
	protected ref array<string> m_aTypes = {};
	protected ref array<SIG_JammingSource> m_aSources = {};
	protected string m_sLastLog;

	// Dessin 3D du satellite et des traits de calcul (refait a chaque rafraichissement)
	protected ref array<ref Shape> m_aShapes = {};
	protected ref array<float> m_aRayFractions = {};
	protected ref array<int> m_aRayCrowns = {};
	static const int COLOR_FOLIAGE = 0xFFFF9900;	// orange
	static const float SAT_MARKER_RADIUS = 25;

	//------------------------------------------------------------------------------------------------
	static void AddUser()
	{
		s_iUsers++;
		if (s_Instance)
			return;

		s_Instance = new JAM_DebugDisplay();
		s_Instance.CreateWidgets();
		GetGame().GetCallqueue().CallLater(s_Instance.Refresh, REFRESH_MS, true);
		Print("[JAM] Fenetre de debug affichee", LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	static void RemoveUser()
	{
		s_iUsers--;
		if (s_iUsers > 0 || !s_Instance)
			return;

		s_iUsers = 0;
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(s_Instance.Refresh);

		s_Instance.DestroyWidgets();
		s_Instance = null;
		Print("[JAM] Fenetre de debug masquee", LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected void CreateWidgets()
	{
		WorkspaceWidget workspace = GetGame().GetWorkspace();
		if (!workspace)
			return;

		// Cadre plein ecran, ignore la souris
		m_wRoot = workspace.CreateWidget(WidgetType.FrameWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS, Color.FromInt(Color.WHITE), 1000);
		if (!m_wRoot)
			return;

		m_wRoot.SetName("JAM_DebugDisplay");
		FrameSlot.SetAnchorMin(m_wRoot, 0, 0);
		FrameSlot.SetAnchorMax(m_wRoot, 1, 1);
		FrameSlot.SetOffsets(m_wRoot, 0, 0, 0, 0);

		for (int i = 0; i < MAX_LINES; i++)
		{
			TextWidget line = TextWidget.Cast(workspace.CreateWidget(WidgetType.TextWidgetTypeID, WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS, Color.FromInt(Color.WHITE), 1001, m_wRoot));
			if (!line)
				continue;

			line.SetFont(FONT);
			line.SetExactFontSize(FONT_SIZE);
			line.SetShadow(2, 0xFF000000, 1, 1, 1);
			FrameSlot.SetPos(line, POS_X, POS_Y + i * LINE_HEIGHT);
			FrameSlot.SetSizeToContent(line, true);
			line.SetText("");
			m_aLineWidgets.Insert(line);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void DestroyWidgets()
	{
		if (m_wRoot)
			m_wRoot.RemoveFromHierarchy();

		m_wRoot = null;
		m_aLineWidgets.Clear();
		m_aShapes.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected void Refresh()
	{
		if (!m_wRoot)
			CreateWidgets();

		m_aLines.Clear();
		m_aShapes.Clear();
		m_aLines.Insert("SignalJammer - debug");
		BuildLines();

		for (int i = 0; i < m_aLineWidgets.Count(); i++)
		{
			string txt = "";
			if (i < m_aLines.Count())
				txt = m_aLines[i];
			m_aLineWidgets[i].SetText(txt);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void BuildLines()
	{
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (!player)
		{
			m_aLines.Insert("Aucun personnage controle");
			return;
		}

		vector pos = player.GetOrigin();

		SIG_JammingManager.GetSources(m_aSources);
		int active = 0;
		float nearest = -1;
		foreach (SIG_JammingSource source : m_aSources)
		{
			if (!source.IsActive())
				continue;

			active++;
			float d = vector.Distance(source.GetPosition(), pos);
			if (nearest < 0 || d < nearest)
				nearest = d;
		}

		m_aLines.Insert(string.Format("Sources : %1 (actives %2)", m_aSources.Count(), active));
		if (nearest >= 0)
			m_aLines.Insert(string.Format("Source active la plus proche : %1 m", Math.Round(nearest)));

		// Intensites (aussi ecrites dans le journal du client quand elles changent)
		string log = "";
		SIG_SignalTypes.GetAll(m_aTypes);
		foreach (string type : m_aTypes)
		{
			int percent = Math.Round(SIG_JammingManager.GetJamming(pos, type) * 100);
			m_aLines.Insert(string.Format("%1 : %2 pourcent", SIG_SignalTypes.GetDisplayName(type), percent));
			log += string.Format(" %1 %2", type, percent);
		}

		if (log != m_sLastLog)
		{
			m_sLastLog = log;
			Print("[JAM] Debug (client) :" + log, LogLevel.NORMAL);
		}

		AddGpsLines(pos);
		AddSatelliteLine(player);
		AddPlayerRadios(player);
	}

	//------------------------------------------------------------------------------------------------
	//! Satellite : traits de l'eventail qui passent (toit, mur, relief) et qualite finale (brouillage compris).
	protected void AddSatelliteLine(IEntity player)
	{
		int clear = SIG_Satellite.GetClearRays(player);
		int visible = Math.Round(SIG_Satellite.GetVisibility(player) * 100);
		int quality = Math.Round(SIG_JammingManager.GetSignalQuality(player, SIG_SignalTypes.SATELLITE) * 100);
		DrawSatellite(player);

		int foliage = 0;
		for (int i = 0; i < m_aRayCrowns.Count(); i++)
		{
			if (m_aRayCrowns[i] > 0 && i < m_aRayFractions.Count() && m_aRayFractions[i] >= 1)
				foliage++;
		}
		m_aLines.Insert(string.Format("Satellite : %1/%2 traits dont %3 sous feuillage (%4 pourcent visible), qualite %5 pourcent", clear, SIG_Satellite.RAY_COUNT, foliage, visible, quality));
	}

	//------------------------------------------------------------------------------------------------
	//! Dessin 3D : boule jaune = satellite (au bout des traits), traits verts = passent,
	//! traits orange = passent mais traversent un feuillage (poids reduit de 30 % par couronne),
	//! traits rouges = coupes (rouge jusqu'a l'obstacle, boule rouge sur l'obstacle, gris ensuite).
	//! Visibles a travers les murs pour voir tout l'eventail.
	protected void DrawSatellite(IEntity player)
	{
		m_aShapes.Clear();

		vector start = SIG_Satellite.GetRayFractions(player, m_aRayFractions, m_aRayCrowns);
		ShapeFlags flags = ShapeFlags.NOZBUFFER;

		vector satPos = start + SIG_Satellite.GetDirection() * SIG_Satellite.RAY_LENGTH;
		m_aShapes.Insert(Shape.CreateSphere(Color.YELLOW, flags | ShapeFlags.NOOUTLINE, satPos, SAT_MARKER_RADIUS));

		for (int i = 0; i < m_aRayFractions.Count(); i++)
		{
			vector end = start + SIG_Satellite.GetRayDirection(i) * SIG_Satellite.RAY_LENGTH;
			float fraction = m_aRayFractions[i];
			if (fraction >= 1)
			{
				int color = Color.GREEN;
				if (i < m_aRayCrowns.Count() && m_aRayCrowns[i] > 0)
					color = COLOR_FOLIAGE;
				AddLine(start, end, color, flags);
				continue;
			}

			vector hitPos = start + (end - start) * fraction;
			AddLine(start, hitPos, Color.RED, flags);
			AddLine(hitPos, end, Color.GRAY, flags);
			// Boule visible de loin : taille selon la distance
			float radius = Math.Max(0.15, vector.Distance(start, hitPos) * 0.01);
			m_aShapes.Insert(Shape.CreateSphere(Color.RED, flags | ShapeFlags.NOOUTLINE, hitPos, radius));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void AddLine(vector from, vector to, int color, ShapeFlags flags)
	{
		vector pts[2];
		pts[0] = from;
		pts[1] = to;
		m_aShapes.Insert(Shape.CreateLines(color, flags, pts, 2));
	}

	//------------------------------------------------------------------------------------------------
	//! GPS : position reelle et position GPS brouillee (calculee par SignalCore, la meme que celle de la
	//! tablette ArtySupport : meme joueur = meme decalage), au format de la tablette, et l'ecart.
	protected void AddGpsLines(vector pos)
	{
		m_aLines.Insert("Position reelle : " + ToGrid(pos));

		if (!SIG_JammingManager.HasGpsSignal(pos))
		{
			m_aLines.Insert("Position GPS : pas de signal");
			return;
		}

		vector gpsPos = SIG_JammingManager.GetGpsPosition(pos, SCR_PlayerController.GetLocalPlayerId());
		float dx = gpsPos[0] - pos[0];
		float dz = gpsPos[2] - pos[2];
		m_aLines.Insert(string.Format("Position GPS : %1 (ecart %2 m)", ToGrid(gpsPos), Math.Round(Math.Sqrt(dx * dx + dz * dz))));
	}

	//------------------------------------------------------------------------------------------------
	//! Position au format de la tablette ArtySupport : "06672 06533" (est, nord, en metres).
	protected static string ToGrid(vector pos)
	{
		return Pad5(Math.Round(pos[0])) + " " + Pad5(Math.Round(pos[2]));
	}

	//------------------------------------------------------------------------------------------------
	//! Entier sur 5 chiffres avec des zeros devant (1438 -> "01438"), comme ArtySupport.
	protected static string Pad5(int value)
	{
		value = Math.Clamp(value, 0, 99999);
		string s = value.ToString();
		while (s.Length() < 5)
			s = "0" + s;
		return s;
	}

	//------------------------------------------------------------------------------------------------
	//! Radios du joueur : portee d'emission (reduite par le serveur) et coupure.
	protected void AddPlayerRadios(IEntity player)
	{
		SCR_GadgetManagerComponent gadgets = SCR_GadgetManagerComponent.GetGadgetManager(player);
		if (!gadgets)
			return;

		AddRadios(gadgets.GetGadgetsByType(EGadgetType.RADIO), "Radio");
		AddRadios(gadgets.GetGadgetsByType(EGadgetType.RADIO_BACKPACK), "Sac radio");
	}

	//------------------------------------------------------------------------------------------------
	protected void AddRadios(array<SCR_GadgetComponent> list, string label)
	{
		if (!list)
			return;

		foreach (SCR_GadgetComponent gadget : list)
		{
			if (!gadget || !gadget.GetOwner())
				continue;

			BaseRadioComponent radio = BaseRadioComponent.Cast(gadget.GetOwner().FindComponent(BaseRadioComponent));
			if (!radio)
				continue;

			int count = radio.TransceiversCount();
			for (int i = 0; i < count; i++)
			{
				BaseTransceiver t = radio.GetTransceiver(i);
				if (!t)
					continue;

				string muted = "";
				if (t.IsMuted())
					muted = " - COUPE";

				m_aLines.Insert(string.Format("%1 canal %2 : portee %3 m, %4 kHz%5", label, i + 1, Math.Round(t.GetRange()), t.GetFrequency(), muted));
			}
		}
	}
}
