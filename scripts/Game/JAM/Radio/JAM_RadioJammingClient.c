//------------------------------------------------------------------------------------------------
//! CLIENT (joueur local) : effets du brouillage RADIO sur la reception.
//!  - Parasites : a chaque reception radio (voix), un son de perturbation, d'autant plus frequent
//!    que le brouillage est fort a la position du joueur.
//!  - Coupure : au-dela de MUTE_THRESHOLD, les recepteurs des radios du joueur sont coupes
//!    (SetMuteState), puis rendus quand il sort de la zone. Seules les radios coupees par ce
//!    script sont rendues (un recepteur coupe par le joueur lui-meme reste coupe).
//! Actif tant qu'au moins un brouilleur existe chez ce joueur (AddUser / RemoveUser).
class JAM_RadioJammingClient
{
	static const int TICK_MS = 500;
	static const float MUTE_THRESHOLD = 0.9;
	static const float CRACKLE_MIN_JAMMING = 0.1;
	static const float CRACKLE_PERIOD_MS = 700;
	//! Son joue pour les parasites (son d'interface vanilla, provisoire : a remplacer par un vrai bruit radio)
	static const string CRACKLE_SOUND_EVENT = "SOUND_RADIO_SIGNAL_LOST";

	protected static ref JAM_RadioJammingClient s_Instance;
	protected static int s_iUsers;

	protected float m_fJamming;
	protected float m_fLastCrackleTime = -100000;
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
			s_Instance.Crackle();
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
	}

	//------------------------------------------------------------------------------------------------
	protected void Crackle()
	{
		if (m_fJamming < CRACKLE_MIN_JAMMING)
			return;

		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return;

		float now = world.GetWorldTime();
		if (now - m_fLastCrackleTime < CRACKLE_PERIOD_MS)
			return;

		m_fLastCrackleTime = now;
		if (Math.RandomFloat01() > m_fJamming)
			return;

		SCR_UISoundEntity.SoundEvent(CRACKLE_SOUND_EVENT);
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
