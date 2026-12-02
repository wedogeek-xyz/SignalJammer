//------------------------------------------------------------------------------------------------
//! Attributs Game Master des brouilleurs.
//! Ils n'apparaissent que sur les entites qui ont un JAM_JammerComponent
//! (ReadVariable retourne null sinon, ce qui masque l'attribut).
//! Ecriture cote serveur : les setters du composant mettent a jour l'etat replique.

//------------------------------------------------------------------------------------------------
class JAM_EditorAttributeHelper
{
	//! Brouilleur de l'objet edite : son propre composant, sinon le brouilleur qui lui est attache
	//! (attribut « Brouilleur attache »). Null si aucun.
	static JAM_JammerComponent GetJammer(Managed item)
	{
		IEntity owner = GetOwner(item);
		if (!owner)
			return null;

		JAM_JammerComponent own = JAM_JammerComponent.Cast(owner.FindComponent(JAM_JammerComponent));
		if (own)
			return own;

		return JAM_JammerComponent.FindAttachedTo(owner);
	}

	//------------------------------------------------------------------------------------------------
	static IEntity GetOwner(Managed item)
	{
		SCR_EditableEntityComponent editableEntity = SCR_EditableEntityComponent.Cast(item);
		if (!editableEntity)
			return null;

		return editableEntity.GetOwner();
	}
}

//------------------------------------------------------------------------------------------------
//! Case a cocher : attacher un brouilleur (invisible) a n'importe quel objet (vehicule, batiment,
//! objet). Le brouilleur suit l'objet et disparait avec lui. Apres l'avoir coche, rouvrir la
//! fenetre d'attributs pour regler rayons et signaux.
//! Masque sur les objets qui sont deja des brouilleurs, les personnages, groupes, marqueurs...
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class JAM_AttachJammerEditorAttribute : SCR_BaseEditorAttribute
{
	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Prefab du brouilleur attache (entite invisible avec JAM_JammerComponent)", "et")]
	protected ResourceName m_sAttachedJammerPrefab;

	//------------------------------------------------------------------------------------------------
	protected bool IsSuitable(Managed item)
	{
		SCR_EditableEntityComponent editableEntity = SCR_EditableEntityComponent.Cast(item);
		if (!editableEntity || !editableEntity.GetOwner())
			return false;

		EEditableEntityType type = editableEntity.GetEntityType();
		if (type != EEditableEntityType.GENERIC && type != EEditableEntityType.VEHICLE && type != EEditableEntityType.ITEM)
			return false;

		// deja un brouilleur par lui-meme (boite, mat) : pas d'attache
		return !editableEntity.GetOwner().FindComponent(JAM_JammerComponent);
	}

	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		if (!IsSuitable(item))
			return null;

		IEntity owner = JAM_EditorAttributeHelper.GetOwner(item);
		return SCR_BaseEditorAttributeVar.CreateBool(JAM_JammerComponent.FindAttachedTo(owner) != null);
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var || !IsSuitable(item))
			return;

		IEntity owner = JAM_EditorAttributeHelper.GetOwner(item);
		JAM_JammerComponent existing = JAM_JammerComponent.FindAttachedTo(owner);
		bool wanted = var.GetBool();

		if (!wanted)
		{
			if (existing)
				existing.DeleteJammer();
			return;
		}

		if (existing)
			return;

		Resource res = Resource.Load(m_sAttachedJammerPrefab);
		if (!res || !res.IsValid())
		{
			Print("[JAM] Prefab du brouilleur attache introuvable : " + m_sAttachedJammerPrefab, LogLevel.ERROR);
			return;
		}

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(params.Transform);
		params.Transform[3] = owner.GetOrigin();

		IEntity ent = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
		if (!ent)
			return;

		JAM_JammerComponent jammer = JAM_JammerComponent.Cast(ent.FindComponent(JAM_JammerComponent));
		if (!jammer)
		{
			Print("[JAM] Le prefab du brouilleur attache n'a pas de JAM_JammerComponent", LogLevel.ERROR);
			RplComponent.DeleteRplEntity(ent, false);
			return;
		}

		jammer.AttachTo(owner);
		Print(string.Format("[JAM] Brouilleur attache a %1", owner.GetPrefabData().GetPrefabName()), LogLevel.NORMAL);
	}
}

//------------------------------------------------------------------------------------------------
//! Case a cocher : brouilleur allume.
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class JAM_ActiveEditorAttribute : SCR_BaseEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		JAM_JammerComponent jammer = JAM_EditorAttributeHelper.GetJammer(item);
		if (!jammer)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool(jammer.IsSwitchedOn());
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		JAM_JammerComponent jammer = JAM_EditorAttributeHelper.GetJammer(item);
		if (jammer)
			jammer.SetSwitchedOn(var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
//! Case a cocher : fenetre de debug (intensite du brouillage, radios du joueur) chez tous les joueurs.
//! Outil de test : DbgUI ne s'affiche en principe que dans le Workbench / la version diag du jeu.
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class JAM_DebugEditorAttribute : SCR_BaseEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		JAM_JammerComponent jammer = JAM_EditorAttributeHelper.GetJammer(item);
		if (!jammer)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool(jammer.IsDebugDisplayed());
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		JAM_JammerComponent jammer = JAM_EditorAttributeHelper.GetJammer(item);
		if (jammer)
			jammer.SetDebugDisplayed(var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
//! Curseur : rayon de brouillage complet OU rayon total (choisi dans la config).
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class JAM_RadiusEditorAttribute : SCR_BaseValueListEditorAttribute
{
	[Attribute("1", UIWidgets.CheckBox, "Coche = rayon total, decoche = rayon de brouillage complet")]
	protected bool m_bIsMax;

	//------------------------------------------------------------------------------------------------
	//! Deux instances (rayon complet et rayon total) de cette classe dans la liste.
	override bool BoolAllowDuplicate()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		JAM_JammerComponent jammer = JAM_EditorAttributeHelper.GetJammer(item);
		if (!jammer)
			return null;

		if (m_bIsMax)
			return SCR_BaseEditorAttributeVar.CreateFloat(jammer.GetMaxRadius());

		return SCR_BaseEditorAttributeVar.CreateFloat(jammer.GetFullRadius());
	}

	//------------------------------------------------------------------------------------------------
	//! Le composant garantit rayon total > rayon complet (le total est repousse si besoin).
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		JAM_JammerComponent jammer = JAM_EditorAttributeHelper.GetJammer(item);
		if (!jammer)
			return;

		if (m_bIsMax)
			jammer.SetRadii(jammer.GetFullRadius(), var.GetFloat());
		else
			jammer.SetRadii(var.GetFloat(), jammer.GetMaxRadius());
	}
}

//------------------------------------------------------------------------------------------------
//! Case a cocher : le brouilleur brouille tel type de signal (identifiant choisi dans la config,
//! ex. RADIO, GPS, SATELLITE, ou un type declare par un autre mod).
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class JAM_SignalTypeEditorAttribute : SCR_BaseEditorAttribute
{
	[Attribute("RADIO", UIWidgets.EditBox, "Identifiant du type de signal (SIG_SignalTypes : RADIO, GPS, SATELLITE...)")]
	protected string m_sSignalType;

	//------------------------------------------------------------------------------------------------
	//! Une instance par type de signal dans la liste.
	override bool BoolAllowDuplicate()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		JAM_JammerComponent jammer = JAM_EditorAttributeHelper.GetJammer(item);
		if (!jammer)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool(jammer.JamsType(m_sSignalType));
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		JAM_JammerComponent jammer = JAM_EditorAttributeHelper.GetJammer(item);
		if (jammer)
			jammer.SetTypeJammed(m_sSignalType, var.GetBool());
	}
}
