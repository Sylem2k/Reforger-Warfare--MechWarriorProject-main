// Visual thrust vectoring only. Core retains authority over flight and altitude hold.
class RW_KestrelPod
{
	IEntity pad;
	vector rest[4];
	ref array<IEntity> fans = {};
	float side;
	float angle;
	float rpm;
	float pitch;
	float bank;
    bool armored;
	bool triple;

	void Attach(IEntity entity, Resource model, float direction)
	{
		pad = entity;
        armored = pad.GetPrefabData() && pad.GetPrefabData().GetPrefabName().Contains("MF_Duct");
		triple = pad.GetPrefabData() && pad.GetPrefabData().GetPrefabName().Contains("AF_Duct");
		if (triple) armored = true;
		side = direction;
		pad.GetLocalTransform(rest);
		EntitySpawnParams p = new EntitySpawnParams();
		p.TransformMode = ETransformMode.WORLD;
		p.Transform[3] = pad.GetOrigin();
		int fanCount = 2;
		if (triple) fanCount = 3;
		for (int i = 0; i < fanCount; i++)
		{
			IEntity rotor = GetGame().SpawnEntityPrefab(model, pad.GetWorld(), p);
			if (!rotor) break;
			pad.AddChild(rotor, -1);
			fans.Insert(rotor);
		}
	}

	void Release()
	{
		foreach (IEntity rotor : fans)
			if (rotor) delete rotor;
		fans.Clear();
		if (pad) pad.SetLocalTransform(rest);
	}

	void Tick(float dt, float thrust, float lateral, float turn, float climb)
	{
		if (!pad) return;
		float blend = dt / (0.22 + dt);
		float power = Math.Clamp(Math.AbsFloat(thrust) * 0.45 + Math.AbsFloat(lateral) * 0.35 + Math.AbsFloat(turn) * 0.25 + climb * 0.6, 0, 1);
		float targetRPM = 97 + 116 * power;
		if (BFA_MechPartHitZone.IsPartDestroyed(pad)) targetRPM = 0;
		rpm += (targetRPM - rpm) * blend;
		angle += dt * rpm * 6;
		angle -= Math.Floor(angle / 360) * 360;
		if (armored)
        {
            float damping = dt / (0.39 + dt);
            pitch += (Math.Clamp(-4 * thrust + 1.1 * turn * side,-4.5,4.5) - pitch) * damping;
            bank += (Math.Clamp(-3 * lateral - 1.2 * turn,-3.5,3.5) - bank) * damping;
        }
        else
        {
        pitch += (-7 * thrust + 3 * turn * side - pitch) * blend;
		bank += (-6 * lateral - 3 * turn - bank) * blend;
        }
		vector tilt[4], pose[4];
		Math3D.AnglesToMatrix(Vector(0, pitch, bank), tilt);
		tilt[3] = vector.Zero;
		Math3D.MatrixMultiply4(rest, tilt, pose);
		pad.SetLocalTransform(pose);
		pad.Update();
		foreach (int i, IEntity rotor : fans)
		{
			if (!rotor) continue;
			float end = -1;
			if (i == 1) end = 1;
			vector spin[4];
			Math3D.AnglesToMatrix(Vector(angle * end * side, 0, 0), spin);
			spin[3] = Vector(0, -0.32, 0.81 * end);
			if (triple) spin[3] = Vector(0, -0.32, 1.68 * (i - 1));
			rotor.SetLocalTransform(spin);
			rotor.Update();
		}
	}
}

modded class BFA_MechMovementComponent
{
	protected ref RW_KestrelPod m_RWPort;
	protected ref RW_KestrelPod m_RWStarboard;
	protected ref Resource m_RWFan;
	protected float m_RWFanCheck;

	// Proxies interpolate the root but never compute terrain support.
	[RplProp()] protected int m_RWClearanceDm;
	[RplProp()] protected bool m_RWHold;
	protected float m_RWNextSample;

	// Height above the same support surface used by flight control.
	float RW_GetHoverClearance()
	{
		if (!Replication.IsServer()) return m_RWClearanceDm * 0.1;
		return Math.Max(0, GetOwner().GetOrigin()[1] - m_fFilteredSupportY - m_fBodyHeight);
	}

	bool RW_HoldingAltitude()
	{
		if (!Replication.IsServer()) return m_RWHold;
		return m_bHoverAltitudeHoldActive;
	}

	protected RW_KestrelPod RW_MountFan(IEntity owner, string name, float side)
	{
		SlotManagerComponent slots = SlotManagerComponent.Cast(owner.FindComponent(SlotManagerComponent));
		if (!slots) return null;
		EntitySlotInfo slot = slots.GetSlotByName(name);
		if (!slot || !slot.GetAttachedEntity()) return null;
		RW_KestrelPod unit = new RW_KestrelPod();
		unit.Attach(slot.GetAttachedEntity(), m_RWFan, side);
		return unit;
	}

	protected void RW_ClearFans()
	{
		if (m_RWPort) m_RWPort.Release();
		if (m_RWStarboard) m_RWStarboard.Release();
		m_RWPort = null;
		m_RWStarboard = null;
	}

	override void OnUpdate(float timeSlice)
	{
		IEntity owner = GetOwner();
		if (!owner) return;
		super.OnUpdate(timeSlice);
		if (GetLocomotionMode() != 2 || !GetGame().InPlayMode()) return;
		if (Replication.IsServer() && m_bSupportFilterInitialized)
		{
			m_RWNextSample -= timeSlice;
			if (m_RWNextSample <= 0)
			{
				m_RWNextSample = 0.125;
				int dm = Math.Round(RW_GetHoverClearance() * 10);
				if (dm != m_RWClearanceDm || m_RWHold != m_bHoverAltitudeHoldActive)
				{
					m_RWClearanceDm = dm;
					m_RWHold = m_bHoverAltitudeHoldActive;
					Replication.BumpMe();
				}
			}
		}
		if (System.IsConsoleApp()) return;
		m_RWFanCheck -= timeSlice;
		if (m_RWFanCheck <= 0)
		{
			m_RWFanCheck = 0.5;
			vector cam[4];
			owner.GetWorld().GetCurrentCamera(cam);
			float range = vector.Distance(cam[3], owner.GetOrigin());
			if (range > 130) RW_ClearFans();
			else if (range < 110)
			{
				if (!m_RWFan && owner.GetPrefabData() && (owner.GetPrefabData().GetPrefabName().Contains("Med_Mech_Frame_Hover") || owner.GetPrefabData().GetPrefabName().Contains("Heavy_Judiciar_Gun_Hover") || owner.GetPrefabData().GetPrefabName().Contains("Assault_Gravemarch_Gun_Hover"))) m_RWFan = Resource.Load("{D71757988E57BFC7}Common/Models/MediumFleet/MF_Blade.et");
                if (!m_RWFan) m_RWFan = Resource.Load("{F04A51B486CA8FC7}Prefabs/Vehicles/Mech/Mech_Parts/Hover/RW_KestrelFan.et");
				if (!m_RWFan || !m_RWFan.IsValid()) return;
				if (!m_RWPort) m_RWPort = RW_MountFan(owner, "HoverPad_L1", -1);
				if (!m_RWStarboard) m_RWStarboard = RW_MountFan(owner, "HoverPad_R1", 1);
			}
		}
		if (!m_RWPort && !m_RWStarboard) return;
		float climb;
		if (owner.GetPhysics()) climb = Math.Clamp(owner.GetPhysics().GetVelocity()[1] / 4.0, 0, 1);
		if (m_RWPort) m_RWPort.Tick(timeSlice, GetForwardInput(), GetRightInput(), GetTurnInput(), climb);
		if (m_RWStarboard) m_RWStarboard.Tick(timeSlice, GetForwardInput(), GetRightInput(), GetTurnInput(), climb);
	}

	override void OnDelete(IEntity owner)
	{
		RW_ClearFans();
		super.OnDelete(owner);
	}
}
