//------------------------------------------------------------------------------------------------
//! Registre des radios d'inventaire (radios portatives et sacs radio : SCR_RadioComponent).
//! Remplace RadioManagerEntity.GetTransceiversInRange, qui fait planter le Workbench
//! (Access violation, 1.9.0.42 ; aucun script vanilla ne l'utilise).
modded class SCR_RadioComponent
{
	protected static ref array<SCR_RadioComponent> s_aJAM_AllRadios = {};

	//------------------------------------------------------------------------------------------------
	//! Toutes les radios d'inventaire existantes sur cette machine (a filtrer par monde de jeu).
	static array<SCR_RadioComponent> JAM_GetAllRadios()
	{
		return s_aJAM_AllRadios;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (!s_aJAM_AllRadios.Contains(this))
			s_aJAM_AllRadios.Insert(this);
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		s_aJAM_AllRadios.RemoveItem(this);
		super.OnDelete(owner);
	}
}
