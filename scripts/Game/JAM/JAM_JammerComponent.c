//------------------------------------------------------------------------------------------------
//! Source de brouillage SignalCore qui s'eteint quand l'objet porteur est detruit.
class JAM_JammerSource : SIG_JammingSource
{
	protected DamageManagerComponent m_DamageManager;

	//------------------------------------------------------------------------------------------------
	void SetDamageManager(DamageManagerComponent damageManager)
	{
		m_DamageManager = damageManager;
	}

	//------------------------------------------------------------------------------------------------
	override bool IsActive()
	{
		if (!super.IsActive())
			return false;

		if (m_DamageManager && m_DamageManager.IsDestroyed())
			return false;

		return true;
	}
}

//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "SignalJammer", description: "Brouilleur radio / GPS / satellite (API SignalCore). L'entite doit avoir un RplComponent (Streamable Disabled).")]
class JAM_JammerComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
//! Transforme l'entite en brouilleur : enregistre une source SignalCore qui suit sa position.
//! Le SERVEUR decide (allume/eteint, rayons, types) ; l'etat est replique et chaque machine
//! met a jour sa propre source, pour que GetJamming donne le meme resultat partout.
class JAM_JammerComponent : ScriptComponent
{
	[Attribute("200", UIWidgets.EditBox, "Rayon de brouillage complet (m) : 100 % jusqu'a cette distance", category: "Brouillage")]
	protected float m_fFullRadius;

	[Attribute("800", UIWidgets.EditBox, "Rayon total (m) : le brouillage baisse jusqu'a 0 % a cette distance", category: "Brouillage")]
	protected float m_fMaxRadius;

	[Attribute("1", UIWidgets.CheckBox, "Brouille la radio", category: "Brouillage")]
	protected bool m_bJamRadio;

	[Attribute("1", UIWidgets.CheckBox, "Brouille le GPS", category: "Brouillage")]
	protected bool m_bJamGps;

	[Attribute("1", UIWidgets.CheckBox, "Brouille le satellite", category: "Brouillage")]
	protected bool m_bJamSatellite;

	[Attribute("", UIWidgets.Auto, "Autres types de signaux brouilles (identifiants declares par d'autres mods, ex. DRONE_LINK)", category: "Brouillage")]
	protected ref array<string> m_aExtraTypes;

	[Attribute("1", UIWidgets.CheckBox, "Allume au depart", category: "Brouillage")]
	protected bool m_bActiveAtStart;

	[Attribute("0", UIWidgets.CheckBox, "Debug : affiche en jeu l'intensite du brouillage a la position du joueur (fenetre DbgUI)", category: "Debug")]
	protected bool m_bDebugDisplay;

	// Etat replique (ecrit par le serveur)
	[RplProp(onRplName: "OnRplStateChanged")]
	protected bool m_bRplActive;

	[RplProp(onRplName: "OnRplStateChanged")]
	protected float m_fRplFullRadius;

	[RplProp(onRplName: "OnRplStateChanged")]
	protected float m_fRplMaxRadius;

	[RplProp(onRplName: "OnRplStateChanged")]
	protected ref array<string> m_aRplTypes = {};

	// Mode « attache a un objet » (brouilleur ajoute par le GM sur un objet quelconque) :
	// le serveur suit l'objet cible et replique sa position ; la source utilise cette position.
	[RplProp(onRplName: "OnRplStateChanged")]
	protected bool m_bRplFollowTarget;

	[RplProp(onRplName: "OnRplStateChanged")]
	protected vector m_vRplTargetPos;

	// Fenetre de debug (DbgUI) : reglable par le GM, repliquee
	[RplProp(onRplName: "OnRplDebugChanged")]
	protected bool m_bRplDebug;

	protected IEntity m_Target;			// serveur : objet suivi
	protected static ref array<JAM_JammerComponent> s_aAttached = {};	// serveur : brouilleurs attaches

	static const float FOLLOW_MIN_MOVE = 2;		// m : deplacement minimal avant de repliquer la position
	static const int FOLLOW_PERIOD_MS = 1000;	// periode de suivi de la cible (serveur)

	protected ref JAM_JammerSource m_Source;
	protected DamageManagerComponent m_DamageManager;
	protected bool m_bDebugRegistered;
	protected bool m_bRadioServerUser;
	protected bool m_bRadioClientUser;

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		SetEventMask(owner, EntityEvent.INIT);

		// Valeurs de depart = attributs du prefab, sur toutes les machines.
		// Chez un client, la replication les remplace ensuite (OnRplStateChanged).
		m_bRplActive = m_bActiveAtStart;
		m_bRplDebug = m_bDebugDisplay;
		m_fRplFullRadius = m_fFullRadius;
		m_fRplMaxRadius = m_fMaxRadius;
		m_aRplTypes.Clear();
		if (m_bJamRadio)
			m_aRplTypes.Insert(SIG_SignalTypes.RADIO);
		if (m_bJamGps)
			m_aRplTypes.Insert(SIG_SignalTypes.GPS);
		if (m_bJamSatellite)
			m_aRplTypes.Insert(SIG_SignalTypes.SATELLITE);
		if (m_aExtraTypes)
		{
			foreach (string t : m_aExtraTypes)
			{
				if (!t.IsEmpty() && !m_aRplTypes.Contains(t))
					m_aRplTypes.Insert(t);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		// Ignore la copie d'apercu du prefab ouvert dans l'editeur du Workbench (monde different, 0 0 0)
		if (!GetGame().GetWorld() || owner.GetWorld() != GetGame().GetWorld())
			return;

		m_DamageManager = DamageManagerComponent.Cast(owner.FindComponent(DamageManagerComponent));

		m_Source = new JAM_JammerSource();
		m_Source.SetOwnerEntity(owner);
		m_Source.SetDamageManager(m_DamageManager);
		ApplyStateToSource();
		SIG_JammingManager.Register(m_Source);

		UpdateDebugDisplay();

		// Effets sur la voix radio : portee reduite (serveur), parasites et coupure (joueur local)
		if (Replication.IsServer())
		{
			JAM_RadioJammingServer.AddUser();
			m_bRadioServerUser = true;
		}
		if (!System.IsConsoleApp())
		{
			JAM_RadioJammingClient.AddUser();
			m_bRadioClientUser = true;
		}

		Print(string.Format("[JAM] Brouilleur enregistre : %1 (%2 / %3 m, actif %4)", owner.GetPrefabData().GetPrefabName(), m_fRplFullRadius, m_fRplMaxRadius, m_bRplActive), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		s_aAttached.RemoveItem(this);
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(UpdateFollow);

		if (m_Source)
			SIG_JammingManager.Unregister(m_Source);

		if (m_bDebugRegistered)
		{
			JAM_DebugDisplay.RemoveUser();
			m_bDebugRegistered = false;
		}

		if (m_bRadioServerUser)
		{
			JAM_RadioJammingServer.RemoveUser();
			m_bRadioServerUser = false;
		}
		if (m_bRadioClientUser)
		{
			JAM_RadioJammingClient.RemoveUser();
			m_bRadioClientUser = false;
		}
	}

	//------------------------------------------------------------------------------------------------
	// LECTURE (toutes machines)
	//------------------------------------------------------------------------------------------------
	//! Allume (interrupteur), meme si l'objet est detruit.
	bool IsSwitchedOn()
	{
		return m_bRplActive;
	}

	//------------------------------------------------------------------------------------------------
	bool IsDestroyed()
	{
		return m_DamageManager && m_DamageManager.IsDestroyed();
	}

	//------------------------------------------------------------------------------------------------
	float GetFullRadius()
	{
		return m_fRplFullRadius;
	}

	//------------------------------------------------------------------------------------------------
	float GetMaxRadius()
	{
		return m_fRplMaxRadius;
	}

	//------------------------------------------------------------------------------------------------
	bool JamsType(string signalType)
	{
		return m_aRplTypes.Contains(signalType);
	}

	//------------------------------------------------------------------------------------------------
	bool IsDebugDisplayed()
	{
		return m_bRplDebug;
	}

	//------------------------------------------------------------------------------------------------
	// MODIFICATION (serveur uniquement : action utilisateur, attributs GM)
	//------------------------------------------------------------------------------------------------
	void SetSwitchedOn(bool on)
	{
		if (!Replication.IsServer() || m_bRplActive == on)
			return;

		m_bRplActive = on;
		OnServerStateChanged();
	}

	//------------------------------------------------------------------------------------------------
	//! Affiche / masque la fenetre de debug chez tous les joueurs.
	void SetDebugDisplayed(bool displayed)
	{
		if (!Replication.IsServer() || m_bRplDebug == displayed)
			return;

		m_bRplDebug = displayed;
		UpdateDebugDisplay();
		Replication.BumpMe();
		Print(string.Format("[JAM] Fenetre de debug : %1", displayed), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	void SetRadii(float fullRadius, float maxRadius)
	{
		if (!Replication.IsServer())
			return;

		m_fRplFullRadius = Math.Max(fullRadius, 0);
		m_fRplMaxRadius = Math.Max(maxRadius, m_fRplFullRadius + 1);
		OnServerStateChanged();
	}

	//------------------------------------------------------------------------------------------------
	void SetTypeJammed(string signalType, bool jammed)
	{
		if (!Replication.IsServer() || signalType.IsEmpty())
			return;

		bool has = m_aRplTypes.Contains(signalType);
		if (jammed == has)
			return;

		if (jammed)
			m_aRplTypes.Insert(signalType);
		else
			m_aRplTypes.RemoveItem(signalType);

		OnServerStateChanged();
	}

	//------------------------------------------------------------------------------------------------
	// ATTACHE A UN OBJET (serveur)
	//------------------------------------------------------------------------------------------------
	//! Le brouilleur suit l'objet cible : il brouille autour de lui, et se supprime quand la cible
	//! est supprimee ou detruite.
	void AttachTo(IEntity target)
	{
		if (!Replication.IsServer() || !target)
			return;

		m_Target = target;
		m_bRplFollowTarget = true;
		m_vRplTargetPos = target.GetOrigin();
		if (!s_aAttached.Contains(this))
			s_aAttached.Insert(this);

		GetGame().GetCallqueue().Remove(UpdateFollow);
		GetGame().GetCallqueue().CallLater(UpdateFollow, FOLLOW_PERIOD_MS, true);
		OnServerStateChanged();
	}

	//------------------------------------------------------------------------------------------------
	//! Serveur : brouilleur attache a cet objet, ou null.
	static JAM_JammerComponent FindAttachedTo(IEntity target)
	{
		if (!target)
			return null;

		foreach (JAM_JammerComponent jammer : s_aAttached)
		{
			if (jammer && jammer.m_Target == target)
				return jammer;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	bool IsAttached()
	{
		return m_bRplFollowTarget;
	}

	//------------------------------------------------------------------------------------------------
	//! Serveur : supprime ce brouilleur (et son entite) ; utilise pour les brouilleurs attaches.
	void DeleteJammer()
	{
		if (!Replication.IsServer())
			return;

		GetGame().GetCallqueue().Remove(UpdateFollow);
		RplComponent.DeleteRplEntity(GetOwner(), false);
	}

	//------------------------------------------------------------------------------------------------
	//! Serveur, periodique : suit la cible ; supprime le brouilleur si elle a disparu ou est detruite.
	protected void UpdateFollow()
	{
		if (!m_Target || m_Target.IsDeleted())
		{
			Print("[JAM] Cible du brouilleur attache supprimee : brouilleur supprime", LogLevel.NORMAL);
			DeleteJammer();
			return;
		}

		DamageManagerComponent damage = DamageManagerComponent.Cast(m_Target.FindComponent(DamageManagerComponent));
		if (damage && damage.IsDestroyed())
		{
			Print("[JAM] Cible du brouilleur attache detruite : brouilleur supprime", LogLevel.NORMAL);
			DeleteJammer();
			return;
		}

		vector pos = m_Target.GetOrigin();
		if (vector.Distance(pos, m_vRplTargetPos) < FOLLOW_MIN_MOVE)
			return;

		m_vRplTargetPos = pos;
		ApplyStateToSource();
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnServerStateChanged()
	{
		ApplyStateToSource();
		Replication.BumpMe();
		Print(string.Format("[JAM] Etat : actif %1, rayons %2 / %3 m", m_bRplActive, m_fRplFullRadius, m_fRplMaxRadius), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	//! Client : l'etat replique a change.
	protected void OnRplStateChanged()
	{
		ApplyStateToSource();
	}

	//------------------------------------------------------------------------------------------------
	//! Client : la fenetre de debug a ete activee / desactivee par le GM.
	protected void OnRplDebugChanged()
	{
		UpdateDebugDisplay();
	}

	//------------------------------------------------------------------------------------------------
	//! Inscrit / desinscrit ce brouilleur aupres de la fenetre de debug selon m_bRplDebug.
	protected void UpdateDebugDisplay()
	{
		if (!m_Source || System.IsConsoleApp())
			return;

		if (m_bRplDebug && !m_bDebugRegistered)
		{
			JAM_DebugDisplay.AddUser();
			m_bDebugRegistered = true;
		}
		else if (!m_bRplDebug && m_bDebugRegistered)
		{
			JAM_DebugDisplay.RemoveUser();
			m_bDebugRegistered = false;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyStateToSource()
	{
		if (!m_Source)
			return;

		if (m_bRplFollowTarget)
		{
			// Position = celle de l'objet cible, repliquee par le serveur
			// (la cible peut ne pas exister chez un client loin d'elle).
			m_Source.SetOwnerEntity(null);
			m_Source.SetFixedPosition(m_vRplTargetPos);
		}
		else
		{
			m_Source.SetOwnerEntity(GetOwner());
		}

		m_Source.SetRadii(m_fRplFullRadius, m_fRplMaxRadius);
		m_Source.SetTypes(m_aRplTypes);
		m_Source.SetActive(m_bRplActive);
	}
}
