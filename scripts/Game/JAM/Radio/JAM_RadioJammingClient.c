//------------------------------------------------------------------------------------------------
//! CLIENT (joueur local) : effets du brouillage RADIO sur la reception.
//!  - Parasites : gresillements en continu quand le joueur parle a la radio (emission) ou recoit une
//!    voix par radio, s'il est dans une zone brouillee. Trois niveaux de volume selon l'intensite.
//!    Sons : projet Sounds/JAM/JAM_Radio.acp (gresillements generes par _dev/tools/genstatic.js).
//!  - Coupure : au-dela de MUTE_THRESHOLD, les recepteurs des radios du joueur sont coupes
//!    (SetMuteState), puis rendus quand il sort de la zone. Seules les radios coupees par ce
//!    script sont rendues (un recepteur coupe par le joueur lui-meme reste coupe).
//! Actif tant qu'au moins un brouilleur existe chez ce joueur (AddUser / RemoveUser).
class JAM_RadioJammingClient
{
	static const int TICK_MS = 250;
	static const float MUTE_THRESHOLD = 0.9;
	static const float CRACKLE_MIN_JAMMING = 0.1;
	static const float CRACKLE_MEDIUM_JAMMING = 0.4;
	static const float CRACKLE_HIGH_JAMMING = 0.7;

	//! Projet son des parasites
	static const ResourceName CRACKLE_SOUND_PROJECT = "{366FCCD655F3C035}Sounds/JAM/JAM_Radio.acp";
	static const string CRACKLE_EVENT_LOW = "SOUND_JAM_STATIC_LOW";
	static const string CRACKLE_EVENT_MEDIUM = "SOUND_JAM_STATIC_MEDIUM";
	static const string CRACKLE_EVENT_HIGH = "SOUND_JAM_STATIC_HIGH";

	protected static ref JAM_RadioJammingClient s_Instance;
	protected static int s_iUsers;

	protected float m_fJamming;
	protected AudioHandle m_hCrackle = AudioHandle.Invalid;
	protected ref array<BaseTransceiver> m_aMutedByJamming = {};

	//------------------------------------------------------------------------------------------------
	static void AddUser()
	{
		s_iUsers++;
		if (s_Instance)
			return;

		s_Instance = new JAM_RadioJammingClient();
		GetGame().GetCallqueue().CallLater(s_Instance.Tick, TICK_MS, true);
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

		s_Instance.UnmuteAll();
		s_Instance = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Appele par SCR_VoNComponent (modded) quand le joueur local recoit de la voix par radio.
	static void OnRadioVoiceReceived(BaseTransceiver receiver)
	{
		if (s_Instance && receiver)
			s_Instance.Crackle(false, "reception");
	}

	//------------------------------------------------------------------------------------------------
	//! Appele par SCR_VONController (modded) quand le joueur local commence a parler a la radio.
	static void OnRadioTransmitStarted()
	{
		if (!s_Instance)
			return;

		// intensite a jour tout de suite (le tick peut avoir jusqu'a 250 ms de retard)
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (player)
			s_Instance.m_fJamming = SIG_JammingManager.GetJamming(player.GetOrigin(), SIG_SignalTypes.RADIO);

		s_Instance.Crackle(true, "debut d'emission");
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick()
	{
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (!player)
		{
			m_fJamming = 0;
			UnmuteAll();
			return;
		}

		m_fJamming = SIG_JammingManager.GetJamming(player.GetOrigin(), SIG_SignalTypes.RADIO);
		if (m_fJamming >= MUTE_THRESHOLD)
			MutePlayerRadios(player);
		else
			UnmuteAll();

		// Emission : gresillements tant que le joueur parle a la radio
		if (IsLocalPlayerTransmittingByRadio())
			Crackle(false, "emission");
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsLocalPlayerTransmittingByRadio()
	{
		PlayerController pc = GetGame().GetPlayerController();
		if (!pc)
			return false;

		SCR_VONController von = SCR_VONController.Cast(pc.FindComponent(SCR_VONController));
		return von && von.JAM_IsTransmittingByRadio();
	}

	//------------------------------------------------------------------------------------------------
	//! \param restart coupe le gresillement en cours pour en lancer un nouveau (debut d'emission)
	//! \param reason texte du journal
	protected void Crackle(bool restart, string reason)
	{
		if (m_fJamming < CRACKLE_MIN_JAMMING)
			return;

		// un gresillement a la fois : le suivant part quand le precedent est fini (son continu)
		if (m_hCrackle != AudioHandle.Invalid && AudioSystem.IsSoundPlayed(m_hCrackle))
		{
			if (!restart)
				return;

			AudioSystem.TerminateSound(m_hCrackle);
		}

		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (!player)
			return;

		string eventName = CRACKLE_EVENT_LOW;
		if (m_fJamming >= CRACKLE_HIGH_JAMMING)
			eventName = CRACKLE_EVENT_HIGH;
		else if (m_fJamming >= CRACKLE_MEDIUM_JAMMING)
			eventName = CRACKLE_EVENT_MEDIUM;

		vector mat[4];
		player.GetTransform(mat);
		m_hCrackle = AudioSystem.PlayEvent(CRACKLE_SOUND_PROJECT, eventName, mat);

		// journal : seulement au debut d'emission et a la reception (pas a chaque relance du son continu)
		if (reason != "emission")
			Print(string.Format("[JAM] Parasites (%1) : %2, brouillage %3 pourcent", reason, eventName, Math.Round(m_fJamming * 100)), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected void MutePlayerRadios(IEntity player)
	{
		SCR_GadgetManagerComponent gadgets = SCR_GadgetManagerComponent.GetGadgetManager(player);
		if (!gadgets)
			return;

		MuteGadgets(gadgets.GetGadgetsByType(EGadgetType.RADIO));
		MuteGadgets(gadgets.GetGadgetsByType(EGadgetType.RADIO_BACKPACK));
	}

	//------------------------------------------------------------------------------------------------
	protected void MuteGadgets(array<SCR_GadgetComponent> list)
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
				if (!t || t.IsMuted())
					continue;

				t.SetMuteState(true);
				m_aMutedByJamming.Insert(t);
				Print(string.Format("[JAM] Recepteur coupe par le brouillage (%1 pourcent)", Math.Round(m_fJamming * 100)), LogLevel.NORMAL);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void UnmuteAll()
	{
		if (m_aMutedByJamming.IsEmpty())
			return;

		foreach (BaseTransceiver t : m_aMutedByJamming)
		{
			if (t && t.IsMuted())
				t.SetMuteState(false);
		}
		Print(string.Format("[JAM] %1 recepteur(s) rendu(s)", m_aMutedByJamming.Count()), LogLevel.NORMAL);
		m_aMutedByJamming.Clear();
	}
}

//------------------------------------------------------------------------------------------------
//! Reception de la voix : previent le brouillage radio (parasites) quand c'est une reception radio.
modded class SCR_VoNComponent
{
	//------------------------------------------------------------------------------------------------
	override protected event void OnReceive(int playerId, bool isSenderEditor, BaseTransceiver receiver, int frequency, float quality)
	{
		super.OnReceive(playerId, isSenderEditor, receiver, frequency, quality);

		if (receiver)
			JAM_RadioJammingClient.OnRadioVoiceReceived(receiver);
	}
}

//------------------------------------------------------------------------------------------------
//! Emission : le joueur local parle-t-il a la radio (canal ou longue portee) ?
modded class SCR_VONController
{
	//------------------------------------------------------------------------------------------------
	bool JAM_IsTransmittingByRadio()
	{
		return m_bIsActive && (m_eVONType == EVONTransmitType.CHANNEL || m_eVONType == EVONTransmitType.LONG_RANGE);
	}

	//------------------------------------------------------------------------------------------------
	//! Debut d'emission : gresillement immediat (un appui bref ne doit pas passer entre deux ticks)
	override protected bool ActivateVON(notnull SCR_VONEntry entry, EVONTransmitType transmitType = EVONTransmitType.NONE)
	{
		bool activated = super.ActivateVON(entry, transmitType);
		if (activated && JAM_IsTransmittingByRadio())
			JAM_RadioJammingClient.OnRadioTransmitStarted();

		return activated;
	}
}
