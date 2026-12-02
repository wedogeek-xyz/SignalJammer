//------------------------------------------------------------------------------------------------
//! SERVEUR : reduit la portee d'emission des radios qui se trouvent dans une zone brouillee (RADIO).
//!   portee = portee d'origine x (1 - intensite), minimum 1 m.
//! La portee d'origine est memorisee et rendue quand la radio sort de la zone, quand le brouilleur
//! s'eteint ou disparait. Les radios du Game Master (IsEditorRadio) ne sont pas touchees.
//! Radios concernees : radios d'inventaire (SCR_RadioComponent, registre JAM_RadioRegistry.c),
//! position = celle du porteur. Les radios fixes (QG, vehicules sans SCR_RadioComponent) ne le sont pas.
//! Actif tant qu'au moins un brouilleur existe sur le serveur (AddUser / RemoveUser).
class JAM_RadioJammingServer
{
	static const int TICK_MS = 1000;
	static const float LOG_STEP = 0.1;	// journal quand l'intensite d'une radio change d'au moins 10 %

	protected static ref JAM_RadioJammingServer s_Instance;
	protected static int s_iUsers;

	// Radios dont la portee a ete modifiee (tableaux paralleles)
	protected ref array<BaseTransceiver> m_aTransceivers = {};
	protected ref array<float> m_aOriginalRanges = {};
	protected ref array<float> m_aLoggedJamming = {};

	// Tampon de travail : emetteurs-recepteurs brouilles a ce tick
	protected ref array<BaseTransceiver> m_aInZone = {};

	//------------------------------------------------------------------------------------------------
	static void AddUser()
	{
		s_iUsers++;
		if (s_Instance)
			return;

		s_Instance = new JAM_RadioJammingServer();
		GetGame().GetCallqueue().CallLater(s_Instance.Tick, TICK_MS, true);
		Print("[JAM] Brouillage radio (serveur) demarre", LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	static void RemoveUser()
	{
		s_iUsers--;
		if (s_iUsers > 0 || !s_Instance)
			return;

		s_iUsers = 0;
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(s_Instance.Tick);

		s_Instance.RestoreAll();
		s_Instance = null;
		Print("[JAM] Brouillage radio (serveur) arrete", LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick()
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return;

		// 1 + 2. Radios d'inventaire brouillees : appliquer la portee reduite
		// (pas de RadioManagerEntity.GetTransceiversInRange : plantage du moteur)
		m_aInZone.Clear();
		foreach (SCR_RadioComponent radioGadget : SCR_RadioComponent.JAM_GetAllRadios())
		{
			if (!radioGadget)
				continue;

			IEntity radioEntity = radioGadget.GetOwner();
			if (!radioEntity || radioEntity.GetWorld() != world)
				continue;

			BaseRadioComponent radio = radioGadget.GetRadioComponent();
			if (!radio || radio.IsEditorRadio())
				continue;

			// position du porteur (personnage, vehicule) si la radio est dans un inventaire
			IEntity root = radioEntity.GetRootParent();
			if (!root)
				root = radioEntity;

			float jamming = SIG_JammingManager.GetJamming(root.GetOrigin(), SIG_SignalTypes.RADIO);
			if (jamming <= 0)
				continue;

			int count = radio.TransceiversCount();
			for (int k = 0; k < count; k++)
			{
				BaseTransceiver t = radio.GetTransceiver(k);
				if (!t)
					continue;

				m_aInZone.Insert(t);
				Apply(t, radio, jamming);
			}
		}

		// 3. Rendre la portee d'origine aux radios sorties de toutes les zones
		for (int i = m_aTransceivers.Count() - 1; i >= 0; i--)
		{
			BaseTransceiver tracked = m_aTransceivers[i];
			if (!tracked)
			{
				RemoveAt(i);
				continue;
			}

			if (!m_aInZone.Contains(tracked))
				Restore(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Apply(BaseTransceiver t, BaseRadioComponent radio, float jamming)
	{
		int idx = m_aTransceivers.Find(t);
		if (idx < 0)
		{
			m_aTransceivers.Insert(t);
			m_aOriginalRanges.Insert(t.GetRange());
			m_aLoggedJamming.Insert(-1);
			idx = m_aTransceivers.Count() - 1;
		}

		float original = m_aOriginalRanges[idx];
		float range = Math.Max(1, original * (1 - jamming));
		if (Math.AbsFloat(t.GetRange() - range) >= 1)
			t.SetRange(range);

		if (Math.AbsFloat(jamming - m_aLoggedJamming[idx]) >= LOG_STEP)
		{
			m_aLoggedJamming[idx] = jamming;
			Print(string.Format("[JAM] Radio %1 : portee %2 -> %3 m (brouillage %4 pourcent)", GetRadioName(radio), Math.Round(original), Math.Round(range), Math.Round(jamming * 100)), LogLevel.NORMAL);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void Restore(int idx)
	{
		BaseTransceiver t = m_aTransceivers[idx];
		if (t)
		{
			t.SetRange(m_aOriginalRanges[idx]);
			Print(string.Format("[JAM] Radio %1 : portee rendue %2 m", GetRadioName(t.GetRadio()), Math.Round(m_aOriginalRanges[idx])), LogLevel.NORMAL);
		}
		RemoveAt(idx);
	}

	//------------------------------------------------------------------------------------------------
	protected void RestoreAll()
	{
		for (int i = m_aTransceivers.Count() - 1; i >= 0; i--)
		{
			Restore(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void RemoveAt(int idx)
	{
		m_aTransceivers.Remove(idx);
		m_aOriginalRanges.Remove(idx);
		m_aLoggedJamming.Remove(idx);
	}

	//------------------------------------------------------------------------------------------------
	protected static string GetRadioName(BaseRadioComponent radio)
	{
		if (!radio || !radio.GetOwner())
			return "?";

		EntityPrefabData data = radio.GetOwner().GetPrefabData();
		if (!data)
			return radio.GetOwner().ToString();

		string name = data.GetPrefabName();
		int slash = name.LastIndexOf("/");
		if (slash >= 0)
			name = name.Substring(slash + 1, name.Length() - slash - 1);

		return name;
	}
}
