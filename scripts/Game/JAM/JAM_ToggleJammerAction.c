//------------------------------------------------------------------------------------------------
//! Action « Allumer / Eteindre le brouilleur » sur un objet qui porte un JAM_JammerComponent.
//! Executee sur le serveur (qui change l'etat replique) ; pas de rediffusion aux clients.
class JAM_ToggleJammerAction : ScriptedUserAction
{
	[Attribute("Allumer le brouilleur", UIWidgets.EditBox, "Nom de l'action quand le brouilleur est eteint")]
	protected LocalizedString m_sTurnOnName;

	[Attribute("Eteindre le brouilleur", UIWidgets.EditBox, "Nom de l'action quand le brouilleur est allume")]
	protected LocalizedString m_sTurnOffName;

	protected JAM_JammerComponent m_Jammer;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Jammer = JAM_JammerComponent.Cast(pOwnerEntity.FindComponent(JAM_JammerComponent));
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		return m_Jammer && !m_Jammer.IsDestroyed();
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!m_Jammer || !Replication.IsServer())
			return;

		m_Jammer.SetSwitchedOn(!m_Jammer.IsSwitchedOn());
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		if (!m_Jammer)
			return false;

		if (m_Jammer.IsSwitchedOn())
			outName = m_sTurnOffName;
		else
			outName = m_sTurnOnName;

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBroadcastScript()
	{
		return false;
	}
}
