//------------------------------------------------------------------------------------------------
//! Fenetre de debug (DbgUI) : intensite du brouillage de chaque type de signal a la position
//! du joueur local, et nombre de sources. Active tant qu'au moins un brouilleur a l'attribut
//! « Debug » coche. Outil de test : visible dans le Workbench (DbgUI).
class JAM_DebugDisplay
{
	protected static ref JAM_DebugDisplay s_Instance;
	protected static int s_iUsers;

	protected ref array<string> m_aTypes = {};
	protected ref array<SIG_JammingSource> m_aSources = {};

	//------------------------------------------------------------------------------------------------
	static void AddUser()
	{
		s_iUsers++;
		if (s_Instance)
			return;

		s_Instance = new JAM_DebugDisplay();
		GetGame().GetCallqueue().CallLater(s_Instance.Draw, 0, true);
	}

	//------------------------------------------------------------------------------------------------
	static void RemoveUser()
	{
		s_iUsers--;
		if (s_iUsers > 0 || !s_Instance)
			return;

		s_iUsers = 0;
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(s_Instance.Draw);

		s_Instance = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void Draw()
	{
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();

		DbgUI.Begin("SignalJammer - debug");
		if (!player)
		{
			DbgUI.Text("Aucun personnage controle");
			DbgUI.End();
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

		DbgUI.Text(string.Format("Sources : %1 (actives %2)", m_aSources.Count(), active));
		if (nearest >= 0)
			DbgUI.Text(string.Format("Source active la plus proche : %1 m", Math.Round(nearest)));

		SIG_SignalTypes.GetAll(m_aTypes);
		foreach (string type : m_aTypes)
		{
			float j = SIG_JammingManager.GetJamming(pos, type);
			DbgUI.Text(string.Format("%1 : %2 pourcent", SIG_SignalTypes.GetDisplayName(type), Math.Round(j * 100)));
		}

		DrawPlayerRadios(player);
		DbgUI.End();
	}

	//------------------------------------------------------------------------------------------------
	//! Radios du joueur : portee d'emission (reduite par le serveur, repliquee ?) et coupure.
	protected void DrawPlayerRadios(IEntity player)
	{
		SCR_GadgetManagerComponent gadgets = SCR_GadgetManagerComponent.GetGadgetManager(player);
		if (!gadgets)
			return;

		DrawRadios(gadgets.GetGadgetsByType(EGadgetType.RADIO), "Radio");
		DrawRadios(gadgets.GetGadgetsByType(EGadgetType.RADIO_BACKPACK), "Sac radio");
	}

	//------------------------------------------------------------------------------------------------
	protected void DrawRadios(array<SCR_GadgetComponent> list, string label)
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

				DbgUI.Text(string.Format("%1 canal %2 : portee %3 m, %4 kHz%5", label, i + 1, Math.Round(t.GetRange()), t.GetFrequency(), muted));
			}
		}
	}
}
