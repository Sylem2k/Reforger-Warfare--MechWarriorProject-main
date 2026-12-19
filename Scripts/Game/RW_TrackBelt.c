// Render-only links. Track entities retain the original damage and repair components.
class RW_TrackBelt
{
	IEntity pod;
	bool tandem;
	vector rest[4];
	vector lastPosition;
	float phase;
	float lift;
	float pitch;
	float targetLift;
	float targetPitch;
	float probeTimer;
	ref array<IEntity> shoes = {};

	// Coordinates from CGS_Track_L/R: two 2.12 m runs and two half circles.
	static const float RADIUS = 0.531;
	static const float RUN = 2.12;
	static const float ARC = 1.6681857;
	static const float LOOP = 7.5763714;
	static const int COUNT = 34;

	ref array<IEntity> hubs = {};
	float endAngle;
	float roadAngle;
	float side;

	void BuildWheels()
	{
		Resource hub = Resource.Load("{5BFF24C38083A41C}Prefabs/Vehicles/Mech/Mech_Parts/Tracks/RW_BastionHub.et");
		if (tandem || (pod.GetPrefabData() && pod.GetPrefabData().GetPrefabName().Contains("MF_Bogie"))) hub = Resource.Load("{ACDA3B2742EE1C12}Common/Models/MediumFleet/MF_Hub.et");
        if (!hub || !hub.IsValid()) return;
		side = 1;
		if (rest[3][0] < 0) side = -1;
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = pod.GetOrigin();
		int wheelCount = 5;
		if (tandem) wheelCount = 10;
		for (int i = 0; i < wheelCount; i++)
		{
			IEntity wheel = GetGame().SpawnEntityPrefab(hub, pod.GetWorld(), params);
			if (!wheel) break;
			pod.AddChild(wheel, -1);
			hubs.Insert(wheel);
		}
		Roll(0);
	}

	void Roll(float travel)
	{
		// Separate angular accumulators prevent a jump when the belt wraps.
		endAngle += travel / 0.37;
		roadAngle += travel / 0.209;
		endAngle -= Math.Floor(endAngle / 6.2831853) * 6.2831853;
		roadAngle -= Math.Floor(roadAngle / 6.2831853) * 6.2831853;
		foreach (int wheelIndex, IEntity wheel : hubs)
		{
			if (!wheel) continue;
			int index = wheelIndex;
			if (index >= 5) index -= 5;
			float angle = roadAngle;
			float radiusScale = 0.209 / 0.37;
			float height = -0.90;
			float z = (index - 2) * 0.55;
			if (index == 0 || index == 4)
			{
				angle = endAngle;
				radiusScale = 1;
				height = -0.67;
				z = (index - 2) * 0.53;
			}
			float c = Math.Cos(angle) * radiusScale;
			float sn = Math.Sin(angle) * radiusScale;
			vector rot[4];
			rot[0] = Vector(side * radiusScale, 0, 0);
			rot[1] = Vector(0, c, sn);
			rot[2] = Vector(0, -side * sn, side * c);
			float edge = 0.401;
			if (tandem)
			{
				edge = 0.811;
				if (wheelIndex < 5) z -= 1.68;
				else z += 1.68;
			}
			rot[3] = Vector(side * edge, height, z);
			wheel.SetLocalTransform(rot);
			wheel.Update();
		}
	}

	void Build(IEntity track, Resource model)
	{
		pod = track;
		tandem = pod.GetPrefabData() && pod.GetPrefabData().GetPrefabName().Contains("AF_Bogie");
		pod.GetLocalTransform(rest);
		lastPosition = pod.GetOrigin();
		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[3] = lastPosition;
		int linkCount = COUNT;
		if (tandem) linkCount *= 2;
		for (int i = 0; i < linkCount; i++)
		{
			IEntity shoe = GetGame().SpawnEntityPrefab(model, pod.GetWorld(), params);
			if (!shoe) break;
			pod.AddChild(shoe, -1);
			shoes.Insert(shoe);
		}
		BuildWheels();
		Pose();
	}

	void Release()
	{
		foreach (IEntity shoe : shoes)
			if (shoe) delete shoe;
		shoes.Clear();
		foreach (IEntity wheel : hubs)
			if (wheel) delete wheel;
		hubs.Clear();
		if (pod) pod.SetLocalTransform(rest);
	}

	void Pose()
	{
		foreach (int i, IEntity shoe : shoes)
		{
			if (!shoe) continue;
			int shoeIndex = i;
			if (shoeIndex >= COUNT) shoeIndex -= COUNT;
			float s = phase + shoeIndex * LOOP / COUNT;
			if (s >= LOOP) s -= LOOP;
			float z;
			float angle = 0;
			if (s < RUN)
				z = s - RUN * 0.5;
			else if (s < RUN + ARC)
			{
				angle = (s - RUN) / RADIUS;
				z = RUN * 0.5 + RADIUS * Math.Sin(angle);
			}
			else if (s < RUN * 2 + ARC)
			{
				angle = Math.PI;
				z = RUN * 1.5 + ARC - s;
			}
			else
			{
				angle = Math.PI + (s - RUN * 2 - ARC) / RADIUS;
				z = -RUN * 0.5 + RADIUS * Math.Sin(angle);
			}
			float c = Math.Cos(angle);
			float sn = Math.Sin(angle);
			vector mat[4];
			mat[0] = "1 0 0";
			mat[1] = Vector(0, c, sn);
			mat[2] = Vector(0, -sn, c);
			if (tandem)
			{
				if (i < COUNT) z -= 1.68;
				else z += 1.68;
			}
			mat[3] = Vector(0, -0.67 + RADIUS * c, z);
			shoe.SetLocalTransform(mat);
			shoe.Update();
		}
	}
}

modded class BFA_MechMovementComponent
{
	protected ref RW_TrackBelt m_RWLeft;
	protected ref RW_TrackBelt m_RWRight;
	protected ref Resource m_RWLink;
	protected float m_RWRangeCheck;

	// A spawned vehicle can have a different world scale than the authored prefab.
	protected bool m_RWCalibrated;
	protected void RW_CalibrateTracks(IEntity owner)
	{
		// Slot children are not populated during ApplyGroundPoint.
		if (GetLocomotionMode() != 1 || !owner) return;
		SlotManagerComponent slots = SlotManagerComponent.Cast(owner.FindComponent(SlotManagerComponent));
		if (!slots) return;
		EntitySlotInfo left = slots.GetSlotByName("Track_L1");
		EntitySlotInfo right = slots.GetSlotByName("Track_R1");
		if (!left || !right || !left.GetAttachedEntity() || !right.GetAttachedEntity()) return;
		vector a[4], b[4];
		left.GetAttachedEntity().GetLocalTransform(a);
		right.GetAttachedEntity().GetLocalTransform(b);
		m_fBodyHeightPilot = (1.274 - (a[3][1] + b[3][1]) * 0.5) * owner.GetScale();
		m_fBodyHeightEmpty = m_fBodyHeightPilot;
		m_fBodyHeight = m_fBodyHeightPilot;
		m_RWCalibrated = true;
	}

	protected RW_TrackBelt RW_CreateBelt(IEntity owner, string name)
	{
		SlotManagerComponent slots = SlotManagerComponent.Cast(owner.FindComponent(SlotManagerComponent));
		if (!slots) return null;
		EntitySlotInfo slot = slots.GetSlotByName(name);
		if (!slot || !slot.GetAttachedEntity()) return null;
		RW_TrackBelt belt = new RW_TrackBelt();
		belt.Build(slot.GetAttachedEntity(), m_RWLink);
		return belt;
	}

	protected void RW_RunBelt(RW_TrackBelt belt, float dt)
	{
		if (!belt || !belt.pod) return;
		IEntity pod = belt.pod;
		vector pos = pod.GetOrigin();
		vector forward = GetOwner().GetTransformAxis(2);
		float scale = Math.Max(GetOwner().GetScale(), 0.01);
		forward.Normalize();
		// Sampling each pod separately includes the signed inside/outside turn arc.
		float distance = vector.Dot(pos - belt.lastPosition, forward) / scale;
		belt.lastPosition = pos;
		if (Math.AbsFloat(distance) > 0.00001 && Math.AbsFloat(distance) < 3)
		{
			belt.Roll(distance);
			belt.phase += distance;
			if (belt.phase >= RW_TrackBelt.LOOP) belt.phase -= RW_TrackBelt.LOOP;
			if (belt.phase < 0) belt.phase += RW_TrackBelt.LOOP;
			belt.Pose();
		}

		belt.probeTimer -= dt;
		if (belt.probeTimer <= 0)
		{
			belt.probeTimer = 0.06;
			vector pivot = GetOwner().CoordToParent(belt.rest[3]);
			vector span = forward * (1.06 * scale);
			float front, rear;
			if (TraceGroundBelow(pivot + span, front) && TraceGroundBelow(pivot - span, rear))
			{
				belt.targetLift = Math.Clamp(((front + rear) * 0.5 - pivot[1]) / scale + 1.274, -0.22, 0.22);
				belt.targetPitch = Math.Clamp((front - rear - 2 * span[1]) / (2.12 * scale), -0.20, 0.20);
			}
		}
		float blend = (11 * dt) / (1 + 11 * dt);
		belt.lift += (belt.targetLift - belt.lift) * blend;
		belt.pitch += (belt.targetPitch - belt.pitch) * blend;
		vector tilt[4], localPose[4];
		float c = Math.Cos(belt.pitch);
		float sn = Math.Sin(belt.pitch);
		tilt[0] = "1 0 0";
		tilt[1] = Vector(0, c, -sn);
		tilt[2] = Vector(0, sn, c);
		tilt[3] = Vector(0, belt.lift, 0);
		Math3D.MatrixMultiply4(belt.rest, tilt, localPose);
		pod.SetLocalTransform(localPose);
		pod.Update();
	}

	protected void RW_ClearBelts()
	{
		if (m_RWLeft) m_RWLeft.Release();
		if (m_RWRight) m_RWRight.Release();
		m_RWLeft = null;
		m_RWRight = null;
	}

	override void OnUpdate(float timeSlice)
	{
		IEntity owner = GetOwner();
		if (!owner) return;
		if (!m_RWCalibrated && GetLocomotionMode() == 1 && GetGame().InPlayMode())
			RW_CalibrateTracks(owner);
		super.OnUpdate(timeSlice);
		if (GetLocomotionMode() != 1 || System.IsConsoleApp() || !GetGame().InPlayMode()) return;
		m_RWRangeCheck -= timeSlice;
		if (m_RWRangeCheck <= 0)
		{
			m_RWRangeCheck = 0.5;
			vector cam[4];
			owner.GetWorld().GetCurrentCamera(cam);
			float range = vector.Distance(cam[3], owner.GetOrigin());
			if (range > 105) RW_ClearBelts();
			else if (range < 85)
			{
				if (!m_RWLink && owner.GetPrefabData() && owner.GetPrefabData().GetPrefabName().Contains("Assault_Gravemarch_Gun_Tracked")) m_RWLink = Resource.Load("{CD483ED8B60374E5}Common/Models/AssaultFleet/AF_Cleat.et");
				if (!m_RWLink && owner.GetPrefabData() && (owner.GetPrefabData().GetPrefabName().Contains("Med_Mech_Frame_Tracked") || owner.GetPrefabData().GetPrefabName().Contains("Heavy_Judiciar_Gun_Tracked"))) m_RWLink = Resource.Load("{FE68ABF1D2DAAA34}Common/Models/MediumFleet/MF_Cleat.et");
                if (!m_RWLink) m_RWLink = Resource.Load("{BA7621AFE3B61B31}Prefabs/Vehicles/Mech/Mech_Parts/Tracks/RW_TreadShoe.et");
				if (!m_RWLink || !m_RWLink.IsValid()) return;
				if (!m_RWLeft) m_RWLeft = RW_CreateBelt(owner, "Track_L1");
				if (!m_RWRight) m_RWRight = RW_CreateBelt(owner, "Track_R1");
			}
		}
		RW_RunBelt(m_RWLeft, timeSlice);
		RW_RunBelt(m_RWRight, timeSlice);
	}

	override void OnDelete(IEntity owner)
	{
		RW_ClearBelts();
		super.OnDelete(owner);
	}
}

