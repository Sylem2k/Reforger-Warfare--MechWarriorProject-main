// Modular mechs can have a rigid root mesh with no animation skeleton.
modded class SCR_VehicleTagData
{
	override protected void InitData(SCR_NameTagConfig config)
	{
		if (!m_Entity || m_Entity.GetAnimation() || !m_Entity.FindComponent(BFA_MechMovementComponent))
		{
			super.InitData(config);
			return;
		}

		// Preserve vehicle visibility settings without requesting character bones.
		if (m_NTDisplay && config && config.m_aVisibilityRuleset)
		{
			SCR_NameTagRulesetBase rules = config.m_aVisibilityRuleset;
			m_fDeadEntitiesCleanup = rules.m_fDeadEntitiesCleanup;
			m_fTagFadeSpeed = 0;
			if (rules.m_fTagFadeTime > 0)
				m_fTagFadeSpeed = 1.0 / rules.m_fTagFadeTime;
		}
		UpdateEntityType();
		m_iSpineBone = -1;
		m_iHeadBone = -1;
		GetName(m_sName, m_aNameParams);
	}
}
