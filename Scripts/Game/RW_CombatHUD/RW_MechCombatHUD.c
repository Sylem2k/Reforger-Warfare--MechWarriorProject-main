//------------------------------------------------------------------------------------------------
//! CGS / RW COMBAT WEAPON HUD - CLIENT-ONLY PRESENTATION LAYER.
//! Integrates with Mech Core's existing cockpit HUD and aiming/crosshair.
//! It reads real hardpoint modules, ammunition, reload status, weapon groups and mech heat.
//! There are no firing, RPC, input, targeting or damage changes in this file.
//! This addon owns the weapon display; Core still owns the actual aiming reticle.
//! Keep this script in MW Gameplay, NOT in the visual Assets addon.
//------------------------------------------------------------------------------------------------
modded class BFA_MechHUDDisplay
{
	static const int RW_COMBAT_MAX_ROWS = 8;
	static const float RW_COMBAT_PANEL_W = 404;
	static const float RW_COMBAT_ROW_H = 45;

	protected bool m_bRwCombatBuilt;
	protected ImageWidget m_wDriveBG, m_wDriveRail, m_wDriveZero, m_wDriveLeg;
	protected TextWidget m_wDriveLabel;

	protected void RW_DriveDisplay(IEntity mech, string station, float x, float y)
	{
		BFA_MechMovementComponent drive = BFA_MechMovementComponent.Cast(mech.FindComponent(BFA_MechMovementComponent));
		bool active = station == "DRIVER" && drive && drive.UsesIndependentWalkerHip();
		Show(m_wDriveBG, active);
		Show(m_wDriveRail, active);
		Show(m_wDriveZero, active);
		Show(m_wDriveLeg, active);
		Show(m_wDriveLabel, active);
		if (!active)
			return;

		float angle = drive.GetIndependentHipYaw() + drive.GetWalkerDriveForwardOffsetDeg();
		CGS_TorsoTwistComponent torso = CGS_TorsoTwistComponent.Find(mech);
		if (torso)
			angle -= torso.GetTwist();
		if (angle > 180)
			angle -= 360;
		if (angle < -180)
			angle += 360;
		string side = "CENTER";
		if (angle > 0.5)
			side = string.Format("R %1 deg", Math.Round(angle));
		else if (angle < -0.5)
			side = string.Format("L %1 deg", Math.Round(-angle));
		BFA_MechControllerComponent pilot = BFA_MechControllerComponent.Cast(mech.FindComponent(BFA_MechControllerComponent));
		int setting = 0;
		if (pilot)
			setting = Math.Round(pilot.GetWalkerThrottle() * 100);
		m_wDriveLabel.SetText(string.Format("LEGS   %1      /      THROTTLE   %2", side, setting) + "%");
		Place(m_wDriveBG, x, y);
		Place(m_wDriveLabel, x + 12, y + 3);
		Place(m_wDriveRail, x + 16, y + 32);
		Place(m_wDriveZero, x + 201, y + 26);
		Place(m_wDriveLeg, x + 198 + 186 * Math.Clamp(angle / 90.0, -1, 1), y + 28);
	}

	protected ImageWidget m_wRwCombatPanel;
	protected ImageWidget m_wRwCombatHeaderBar;
	protected TextWidget m_wRwCombatTitle;
	protected TextWidget m_wRwCombatMode;
	protected TextWidget m_wRwCombatGroups;
	protected TextWidget m_wRwCombatHeat;

	protected ref array<ImageWidget> m_aRwCombatRowBg = {};
	protected ref array<ImageWidget> m_aRwCombatRowStripe = {};
	protected ref array<TextWidget> m_aRwCombatRowName = {};
	protected ref array<TextWidget> m_aRwCombatRowStatus = {};
	protected ref array<TextWidget> m_aRwCombatRowDetail = {};
	protected ref array<ImageWidget> m_aRwCombatRowBarBg = {};
	protected ref array<ImageWidget> m_aRwCombatRowBar = {};

	protected ref array<ImageWidget> m_aRwAimDecor = {};
	protected TextWidget m_wRwAimMode;
	protected TextWidget m_wRwAimDistance;
	protected TextWidget m_wRwAimContext; // weapon-type targeting info, not an unverified lock state

	//------------------------------------------------------------------------------------------------
	protected Color RW_CombatTypeColor(RW_EquipmentEntry entry)
	{
		if (entry)
		{
			if (entry.m_eType == RW_EHardpointType.ENERGY)
				return new Color(0.23, 0.88, 0.87, 0.98);
			if (entry.m_eType == RW_EHardpointType.BALLISTIC)
				return new Color(1, 0.73, 0.35, 0.98);
			if (entry.m_eType == RW_EHardpointType.MISSILE)
				return new Color(0.72, 0.62, 1, 0.98);
			if (entry.m_eType == RW_EHardpointType.SUPPORT)
				return new Color(0.45, 0.9, 0.61, 0.98);
		}
		return new Color(0.8, 0.87, 0.9, 0.98);
	}

	//------------------------------------------------------------------------------------------------
	protected string RW_CombatTypeName(RW_EquipmentEntry entry)
	{
		if (entry)
		{
			if (entry.m_eType == RW_EHardpointType.ENERGY)
				return "ENERGY";
			if (entry.m_eType == RW_EHardpointType.BALLISTIC)
				return "BALLISTIC";
			if (entry.m_eType == RW_EHardpointType.MISSILE)
				return "MISSILE";
			if (entry.m_eType == RW_EHardpointType.SUPPORT)
				return "SUPPORT";
			if (entry.m_eType == RW_EHardpointType.MELEE)
				return "MELEE";
		}
		return "WEAPON";
	}

	//------------------------------------------------------------------------------------------------
	protected void RW_BuildCombatHUD()
	{
		// PanelRect / PanelText are Mech Core helpers. Their widgets are tracked by
		// the base HUD and destroyed when the player exits the crew station.
		m_bRwCombatBuilt = true;
		Color background = new Color(0.025, 0.05, 0.063, 0.94);
		Color title = new Color(0.27, 0.91, 0.92, 1);
		Color white = new Color(0.94, 0.98, 1, 1);
		Color muted = new Color(0.62, 0.73, 0.77, 1);

		m_wDriveBG = PanelRect(404, 44, background);
		m_wDriveRail = PanelRect(372, 2, muted);
		m_wDriveZero = PanelRect(2, 14, white);
		m_wDriveLeg = PanelRect(8, 10, new Color(1, 0.73, 0.35, 1));
		m_wDriveLabel = PanelText(380, 22, 15, title);
		m_wRwCombatPanel = PanelRect(RW_COMBAT_PANEL_W, 160, background);
		m_wRwCombatHeaderBar = PanelRect(RW_COMBAT_PANEL_W, 3, title);
		m_wRwCombatTitle = PanelText(RW_COMBAT_PANEL_W - 20, 26, 20, white);
		m_wRwCombatMode = PanelText(RW_COMBAT_PANEL_W - 20, 22, 16, title);
		m_wRwCombatGroups = PanelText(RW_COMBAT_PANEL_W - 20, 23, 16, muted);
		m_wRwCombatHeat = PanelText(RW_COMBAT_PANEL_W - 20, 24, 16, white);

		for (int i = 0; i < RW_COMBAT_MAX_ROWS; i++)
		{
			m_aRwCombatRowBg.Insert(PanelRect(RW_COMBAT_PANEL_W - 16, RW_COMBAT_ROW_H - 3, new Color(0.07, 0.13, 0.16, 0.94)));
			m_aRwCombatRowStripe.Insert(PanelRect(4, RW_COMBAT_ROW_H - 3, title));
			m_aRwCombatRowName.Insert(PanelText(215, 20, 16, white));
			m_aRwCombatRowStatus.Insert(PanelText(134, 20, 15, title));
			m_aRwCombatRowDetail.Insert(PanelText(RW_COMBAT_PANEL_W - 35, 18, 15, muted));
			m_aRwCombatRowBarBg.Insert(PanelRect(RW_COMBAT_PANEL_W - 33, 3, new Color(0.11, 0.24, 0.27, 1)));
			m_aRwCombatRowBar.Insert(PanelRect(RW_COMBAT_PANEL_W - 33, 3, title));
		}

		// Corner brackets sit BEHIND Core's real moving crosshair (Core uses SORT 1000).
		// No fake missile locks, fake targets or duplicate crosshair centre dot.
		for (int k = 0; k < 8; k++)
		{
			if (k < 4)
				m_aRwAimDecor.Insert(PanelRect(16, 2, title));
			else
				m_aRwAimDecor.Insert(PanelRect(2, 16, title));
		}
		m_wRwAimMode = PanelText(220, 22, 16, title);
		m_wRwAimDistance = PanelText(220, 20, 12, muted);
		m_wRwAimContext = PanelText(270, 20, 12, muted);
	}

	//------------------------------------------------------------------------------------------------
	protected void RW_HideCoreWeaponsPanel()
	{
		// Replaces only the OLD weapon list. Core's hull/leg/damage/AMS panels remain.
		Show(m_wWeaponsBg, false);
		Show(m_wWeaponsTitle, false);
		Show(m_wOtherGroups, false);
		for (int i = 0; i < m_aRowName.Count(); i++)
		{
			Show(m_aRowName[i], false);
			Show(m_aRowAmmo[i], false);
			Show(m_aRowBarBg[i], false);
			Show(m_aRowBar[i], false);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void RW_ShowCombat(bool visible)
	{
		Show(m_wRwCombatPanel, visible);
		Show(m_wRwCombatHeaderBar, visible);
		Show(m_wRwCombatTitle, visible);
		Show(m_wRwCombatMode, visible);
		Show(m_wRwCombatGroups, visible);
		Show(m_wRwCombatHeat, visible);
		for (int i = 0; i < RW_COMBAT_MAX_ROWS; i++)
		{
			Show(m_aRwCombatRowBg[i], false);
			Show(m_aRwCombatRowStripe[i], false);
			Show(m_aRwCombatRowName[i], false);
			Show(m_aRwCombatRowStatus[i], false);
			Show(m_aRwCombatRowDetail[i], false);
			Show(m_aRwCombatRowBarBg[i], false);
			Show(m_aRwCombatRowBar[i], false);
		}
		RW_ShowAim(false);
	}

	//------------------------------------------------------------------------------------------------
	protected void RW_ShowAim(bool visible)
	{
		foreach (ImageWidget corner : m_aRwAimDecor)
			Show(corner, visible);
		Show(m_wRwAimMode, visible);
		Show(m_wRwAimDistance, visible);
		Show(m_wRwAimContext, visible);
	}

	//------------------------------------------------------------------------------------------------
	protected void RW_UpdateAim(IEntity mech, string station, WorkspaceWidget ws, BFA_MechWeaponModuleComponent primary, RW_EquipmentEntry category, Color accent)
	{
		if (!primary || !GetGame().GetWorld())
		{
			RW_ShowAim(false);
			return;
		}

		BFA_MechAimComponent aim = BFA_MechAimComponent.Cast(mech.FindComponent(BFA_MechAimComponent));
		if (!aim)
		{
			RW_ShowAim(false);
			return;
		}

		// Use exactly the same station convergence point as Mech Core's original crosshair.
		vector worldPoint = mech.CoordToParent(aim.GetAimLocalPointForStation(station));
		vector camera[4];
		GetGame().GetWorld().GetCurrentCamera(camera);
		if (vector.Dot(worldPoint - camera[3], camera[2]) < 1)
		{
			RW_ShowAim(false);
			return;
		}

		vector pixel = ws.ProjWorldToScreen(worldPoint, GetGame().GetWorld());
		float x = pixel[0];
		float y = pixel[1];
		float screenW = ws.DPIUnscale(ws.GetWidth());
		float screenH = ws.DPIUnscale(ws.GetHeight());
		if (x < 92 || y < 90 || x > screenW - 300 || y > screenH - 145)
		{
			RW_ShowAim(false);
			return;
		}

		RW_ShowAim(true);
		// Different bank types change the surrounding brackets, not Core's true aim point.
		// ENERGY: compact precision frame, BALLISTIC: mid-size lead frame,
		// MISSILE: wide acquisition frame. None implies an actual target lock.
		float halfSize = 45;
		if (category)
		{
			if (category.m_eType == RW_EHardpointType.ENERGY)
				halfSize = 36;
			else if (category.m_eType == RW_EHardpointType.BALLISTIC)
				halfSize = 49;
			else if (category.m_eType == RW_EHardpointType.MISSILE)
				halfSize = 58;
		}
		float left = x - halfSize;
		float right = x + halfSize - 16;
		float top = y - halfSize;
		float bottom = y + halfSize - 2;
		Place(m_aRwAimDecor[0], left, top);
		Place(m_aRwAimDecor[1], right, top);
		Place(m_aRwAimDecor[2], left, bottom);
		Place(m_aRwAimDecor[3], right, bottom);
		Place(m_aRwAimDecor[4], left, top);
		Place(m_aRwAimDecor[5], x + halfSize - 2, top);
		Place(m_aRwAimDecor[6], left, y + halfSize - 16);
		Place(m_aRwAimDecor[7], x + halfSize - 2, y + halfSize - 16);
		foreach (ImageWidget segment : m_aRwAimDecor)
			segment.SetColor(accent);

		Place(m_wRwAimMode, x + 67, y - 27);
		Place(m_wRwAimDistance, x + 67, y - 6);
		Place(m_wRwAimContext, x + 67, y + 13);
		m_wRwAimMode.SetText(RW_CombatTypeName(category) + " / " + ShortName(primary.GetDisplayName(), 16));
		m_wRwAimMode.SetColor(accent);
		int distance = Math.Round(vector.Distance(camera[3], worldPoint));
		m_wRwAimDistance.SetText(string.Format("AIM POINT %1 m", distance));

		// Report only Core/gameplay values that are actually available on this client.
		// LRM lock authority is server-side in RW_LRMWeapon; do not invent a progress bar.
		string context = "DIRECT FIRE";
		if (RW_LRMWeapon.Cast(primary))
		{
			context = "LRM / SERVER LOCK REQUIRED";
		}
		else if (RW_LaserWeapon.Cast(primary))
		{
			context = string.Format("LASER / RANGE %1 m", Math.Round(primary.GetAimRange()));
		}
		else if (category && category.m_eType == RW_EHardpointType.MISSILE)
		{
			context = "MISSILE / TRAJECTORY";
		}
		else if (primary.GetLeadSpeed() > 0)
		{
			context = string.Format("BALLISTIC / %1 m/s LEAD", Math.Round(primary.GetLeadSpeed()));
		}
		m_wRwAimContext.SetText(context);
		m_wRwAimContext.SetColor(accent);
	}

	//------------------------------------------------------------------------------------------------
	override void Update(IEntity mech, string station)
	{
		super.Update(mech, station);
		if (!mech || !GetGame() || !GetGame().GetWorkspace())
			return;

		if (!m_bRwCombatBuilt)
			RW_BuildCombatHUD();
		RW_HideCoreWeaponsPanel();

		BFA_MechCoreComponent core = BFA_MechCoreComponent.Cast(mech.FindComponent(BFA_MechCoreComponent));
		bool canAim = core && core.CanStationAim(station);
		if (!canAim)
		{
			RW_DriveDisplay(mech, "", 0, 0);
			RW_ShowCombat(false);
			return;
		}

		WorkspaceWidget ws = GetGame().GetWorkspace();
		float sw = ws.DPIUnscale(ws.GetWidth());
		float sh = ws.DPIUnscale(ws.GetHeight());
		CGS_PilotHUDComponent cfg = CGS_PilotHUDComponent.Find(mech);
		bool cockpit = cfg && cfg.m_bEnabled && cfg.m_bReferenceLayout;
		if (cockpit)
		{
			m_aWeapons.Clear();
			m_aGroups.Clear();
			core.GetUsableWeaponGroups(station, m_aGroups);
			BFA_MechHUD.GetStationWeapons(mech, station, core.GetSelectedWeaponGroup(station), m_aWeapons);
		}
		// Keep the selected bank first. Custom groups may share a hardpoint.
		array<int> rowBanks = {};
		for (int active = 0; active < m_aWeapons.Count(); active++)
			rowBanks.Insert(core.GetSelectedWeaponGroup(station));
		array<BFA_MechWeaponModuleComponent> bankWeapons = {};
		foreach (int bank : m_aGroups)
		{
			if (bank == core.GetSelectedWeaponGroup(station)) continue;
			bankWeapons.Clear();
			BFA_MechHUD.GetStationWeapons(mech, station, bank, bankWeapons);
			foreach (BFA_MechWeaponModuleComponent extra : bankWeapons)
			{
				if (!extra || m_aWeapons.Contains(extra)) continue;
				m_aWeapons.Insert(extra);
				rowBanks.Insert(bank);
			}
		}
		int count = Math.Min(m_aWeapons.Count(), RW_COMBAT_MAX_ROWS);
		float panelH = 108 + Math.Max(count, 2) * RW_COMBAT_ROW_H;
		float px = sw - RW_COMBAT_PANEL_W - MARGIN;
		float py = Math.Max(60, sh - panelH - MARGIN);
		int group = core.GetSelectedWeaponGroup(station);

		RW_ShowCombat(true);
		if (cockpit)
			RW_DriveDisplay(mech, "", 0, 0);
		else
			RW_DriveDisplay(mech, station, px, py - 49);
		FrameSlot.SetSize(m_wRwCombatPanel, RW_COMBAT_PANEL_W, panelH);
		Place(m_wRwCombatPanel, px, py);
		Place(m_wRwCombatHeaderBar, px, py);
		Place(m_wRwCombatTitle, px + 12, py + 9);
		Place(m_wRwCombatMode, px + 12, py + 34);
		Place(m_wRwCombatGroups, px + 12, py + panelH - 44);
		Place(m_wRwCombatHeat, px + 12, py + panelH - 23);
		m_wRwCombatTitle.SetText("FIRE CONTROL");
		m_wRwCombatMode.SetText(string.Format("%1  /  GROUP %2", station, group));

		string fireMode = "GROUP FIRE";
		BFA_MechWeaponComponent router = BFA_MechWeaponComponent.Cast(mech.FindComponent(BFA_MechWeaponComponent));
		if (router && router.IsChainFire(group))
			fireMode = "CHAIN FIRE";
		m_wRwCombatMode.SetText(string.Format("%1  /  GROUP %2  /  %3", station, group, fireMode));

		string others;
		foreach (int g : m_aGroups)
		{
			if (g != group)
				others = others + string.Format("  [%1]", g);
		}
		if (!others.IsEmpty()) others = "BANKS" + others;
		m_wRwCombatGroups.SetText(others);

		CGS_MechHeatComponent heat = CGS_MechHeatComponent.Find(mech);
		string heatInfo = "REACTOR HEAT  --";
		bool shutDown = false;
		bool hot = false;
		if (heat)
		{
			int pct = Math.Round(heat.GetHeat01() * 100);
			heatInfo = string.Format("REACTOR HEAT %1", pct) + "%";
			shutDown = heat.IsShutDown();
			hot = heat.IsOverheated();
			if (shutDown)
				heatInfo = heatInfo + "  /  SHUTDOWN";
			else if (hot)
				heatInfo = heatInfo + "  /  OVERHEAT";
		}
		m_wRwCombatHeat.SetText(heatInfo);
		if (hot)
			m_wRwCombatHeat.SetColor(new Color(1, 0.35, 0.35, 1));
		else
			m_wRwCombatHeat.SetColor(new Color(0.67, 0.82, 0.84, 1));

		RW_EquipmentCatalog catalog = RW_EquipmentCatalog.Get();
		RW_EquipmentEntry firstType;
		BFA_MechWeaponModuleComponent firstWeapon;
		for (int i = 0; i < count; i++)
		{
			BFA_MechWeaponModuleComponent weapon = m_aWeapons[i];
			if (!weapon)
				continue;
			RW_EquipmentEntry type;
			if (catalog)
				type = catalog.Find(weapon.GetModuleId());
			Color color = RW_CombatTypeColor(type);
			if (!firstWeapon)
			{
				firstWeapon = weapon;
				firstType = type;
			}

			float ry = py + 58 + i * RW_COMBAT_ROW_H;
			Show(m_aRwCombatRowBg[i], true);
			Show(m_aRwCombatRowStripe[i], true);
			Show(m_aRwCombatRowName[i], true);
			Show(m_aRwCombatRowStatus[i], true);
			Show(m_aRwCombatRowDetail[i], true);
			Show(m_aRwCombatRowBarBg[i], true);
			Show(m_aRwCombatRowBar[i], true);
			Place(m_aRwCombatRowBg[i], px + 8, ry);
			Place(m_aRwCombatRowStripe[i], px + 8, ry);
			Place(m_aRwCombatRowName[i], px + 19, ry + 3);
			Place(m_aRwCombatRowStatus[i], px + 257, ry + 3);
			Place(m_aRwCombatRowDetail[i], px + 19, ry + 22);
			Place(m_aRwCombatRowBarBg[i], px + 19, ry + 40);
			Place(m_aRwCombatRowBar[i], px + 19, ry + 40);
			m_aRwCombatRowStripe[i].SetColor(color);
			m_aRwCombatRowName[i].SetText(string.Format("[%1] %2", rowBanks[i], ShortName(weapon.GetDisplayName(), 19)));

			int cycleMs = weapon.GetCycleRemainingMs();
			string status = "READY";
			if (shutDown)
				status = "SHUTDOWN";
			else if (weapon.IsReloading())
				status = "RELOADING";
			else if (!weapon.HasAmmo())
				status = "EMPTY";
			else if (hot)
				status = "OVERHEAT";
			else if (cycleMs > 0)
				status = string.Format("CYCLE %1s", Math.Ceil(cycleMs / 100.0) / 10.0);
			if (status == "READY")
			{
				RW_LRMWeapon rack = RW_LRMWeapon.Cast(weapon);
				CGS_TargetDesignator tag = CGS_TargetDesignator.Cast(weapon);
				if (rack && !rack.IsBarrageMode())
				{
					status = "NEED LOCK";
					if (!Replication.IsServer()) status = "GUIDED";
					else if (rack.HasLRMLock()) status = "LOCKED";
				}
				if (tag && tag.IsLaserOn()) status = "LASING";
			}
			m_aRwCombatRowStatus[i].SetText(status);
			if (status == "READY" || status == "LOCKED" || status == "LASING")
				m_aRwCombatRowStatus[i].SetColor(new Color(0.52, 0.98, 0.65, 1));
			else
				m_aRwCombatRowStatus[i].SetColor(new Color(1, 0.65, 0.43, 1));

			string hp = ShortName(weapon.GetHardpointName(), 16);
			if (hp.IsEmpty())
				hp = "MODULE";
			string detail = RW_CombatTypeName(type) + "  /  " + hp;
			if (weapon.UsesAmmo())
				detail = detail + string.Format("  /  AMMO %1", AmmoText(weapon));
			else
				detail = detail + string.Format("  /  HEAT +%1", Math.Round(weapon.GetHeatPerShot() * 10) / 10.0);
			m_aRwCombatRowDetail[i].SetText(detail);

			float fill = 1;
			if (weapon.IsReloading())
				fill = weapon.GetReloadProgress();
			else if (cycleMs > 0)
				fill = 1.0 - (cycleMs * 1.0 / Math.Max(weapon.GetCycleDurationMs(), 1));
			else if (weapon.UsesAmmo() && weapon.GetMagazineSize() > 0)
			{
				float magazineSize = weapon.GetMagazineSize();
				fill = weapon.GetRoundsInMagazine() / magazineSize;
			}
			FrameSlot.SetSize(m_aRwCombatRowBar[i], Math.Max(2, (RW_COMBAT_PANEL_W - 33) * Math.Clamp(fill, 0, 1)), 3);
			m_aRwCombatRowBar[i].SetColor(color);
		}

		if (count == 0)
		{
			Show(m_aRwCombatRowName[0], true);
			Show(m_aRwCombatRowStatus[0], true);
			Place(m_aRwCombatRowName[0], px + 18, py + 84);
			Place(m_aRwCombatRowStatus[0], px + 255, py + 84);
			m_aRwCombatRowName[0].SetText("NO WEAPONS FITTED");
			m_aRwCombatRowStatus[0].SetText("");
		}
		RW_UpdateAim(mech, station, ws, firstWeapon, firstType, RW_CombatTypeColor(firstType));
		if (cockpit)
		{
			Show(m_wRwAimMode, false);
			Show(m_wRwAimDistance, false);
			Show(m_wRwAimContext, false);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void Destroy()
	{
		// Core cleans PanelRect/PanelText widgets. Clear references so a later crew
		// entry rebuilds from scratch after a weapon/loadout change.
		super.Destroy();
		m_bRwCombatBuilt = false;
		m_wRwCombatPanel = null;
		m_wRwCombatHeaderBar = null;
		m_wRwCombatTitle = null;
		m_wRwCombatMode = null;
		m_wRwCombatGroups = null;
		m_wRwCombatHeat = null;
		m_wRwAimMode = null;
		m_wRwAimDistance = null;
		m_wRwAimContext = null;
		m_aRwCombatRowBg.Clear();
		m_aRwCombatRowStripe.Clear();
		m_aRwCombatRowName.Clear();
		m_aRwCombatRowStatus.Clear();
		m_aRwCombatRowDetail.Clear();
		m_aRwCombatRowBarBg.Clear();
		m_aRwCombatRowBar.Clear();
		m_aRwAimDecor.Clear();
	}
}


//------------------------------------------------------------------------------------------------
//! Mech Core's reference cockpit HUD also draws a weapon list. With RW Combat
//! HUD installed that would put TWO independently-owned weapon panels in the
//! bottom-right corner. Keep RW's detailed real-weapon/group/heat panel and
//! suppress ONLY the duplicate reference weapon list.
//!
//! Other reference HUD sections (compass, component health, radar, actual
//! bore/rocket pips, incoming missile warning) remain driven by Mech Core.
//! This modded class exists only in the downstream Warfare addon, so Core
//! remains standalone and displays its own weapons when RW isn't installed.
//------------------------------------------------------------------------------------------------
modded class CGS_MWReferenceHUD
{
    protected ImageWidget m_wPort, m_wStarboard, m_wCourse, m_wRangePlate, m_wScanPlate;
    protected TextWidget m_wVelocity;
    protected ImageWidget m_wBridge, m_wBearingTick, m_wArmorEdge, m_wWaistDot, m_wStrideDot;
    protected TextWidget m_wBearingText, m_wDriveText, m_wPowerText, m_wAlert, m_wSystems;
    protected ref array<ImageWidget> m_aThrottleScale = {};
    protected ref array<ImageWidget> m_aThermalScale = {};
    protected ref array<ImageWidget> m_aScope = {};
    protected ref array<ImageWidget> m_aWaist = {};
    protected ref Color m_Cyan = new Color(0.30, 0.94, 0.98, 1);
    protected ref Color m_Amber = new Color(1, 0.72, 0.27, 1);
    protected ref Color m_Ink = new Color(0.014, 0.046, 0.068, 0.85);
    protected ref Color m_Idle = new Color(0.12, 0.24, 0.29, 0.82);
    protected ref Color m_Danger = new Color(1, 0.26, 0.14, 1);

    override protected void Build()
    {
        super.Build();
        m_wBridge = Rect(700, 84, m_Ink, -1);
        m_wPort = Rect(150, 62, m_Ink, -1);
        m_wStarboard = Rect(144, 34, m_Ink, -1);
        m_wCourse = Rect(176, 28, m_Ink, -1);
        m_wRangePlate = Rect(98, 26, m_Ink, -1);
        m_wScanPlate = Rect(166, 26, m_Ink, -1);
        m_wVelocity = Text(140, 28, 18, m_Cyan);
        Size(m_wTargetReadout, 115, 27);
        Size(m_wWeaponAimLegend, 158, 24);
        Size(m_wRadarCaption, 190, 25);
        foreach (ImageWidget tick : m_aTapeTicks) Tint(tick, m_Cyan);
        foreach (ImageWidget sight : m_aSightOuter) Size(sight, 4, 5);
        m_wBearingTick = Rect(5, 15, m_Amber, 1);
        m_wBearingText = Text(220, 26, 18, m_Amber);
        m_wDriveText = Text(192, 30, 20, m_Amber);
        m_wPowerText = Text(160, 30, 20, m_Cyan);
        m_wAlert = Text(260, 30, 22, m_Danger);
        m_wSystems = Text(380, 26, 17, m_Cyan);
        m_wArmorEdge = Rect(378, 3, m_Cyan, 1);
        m_wWaistDot = Rect(10, 10, m_Amber, 2);
        m_wStrideDot = Rect(7, 7, m_Cyan, 2);
        for (int i = 0; i < 20; i++)
        {
            m_aThrottleScale.Insert(Rect(19, 6, m_Idle));
            m_aThermalScale.Insert(Rect(19, 6, m_Idle));
        }
        for (int j = 0; j < 37; j++)
            m_aWaist.Insert(Rect(4, 4, m_Cyan));
        for (int row = 0; row < 48; row++)
        {
            float dy = (row - 23.5) * 4;
            float width = 2 * Math.Sqrt(9216 - dy * dy);
            m_aScope.Insert(Rect(width, 4, m_Ink, -2));
        }
        m_wWeaponAimLegend.SetExactFontSize(16);
        m_wHeading.SetExactFontSize(23);
        m_wHipBearing.SetExactFontSize(16);
        m_wTargetReadout.SetExactFontSize(17);
        m_wRadarCaption.SetExactFontSize(16);
        m_wArmorTitle.SetExactFontSize(17);
        m_wArmorValue.SetExactFontSize(21);
        m_wHeatSpeed.SetExactFontSize(18);
        foreach (TextWidget label : m_aTapeLabels)
        {
            label.SetExactFontSize(16);
            Size(label, 48, 21);
        }
        foreach (ImageWidget dot : m_aRadarRings)
            Tint(dot, new Color(0.42, 0.91, 0.95, 0.72));
        Tint(m_wArmorPanel, m_Ink);
        Tint(m_wRadarTorso, m_Amber);
        Tint(m_wRadarSelf, m_Cyan);
    }

    override void Destroy()
    {
        m_aScope.Clear();
        m_aWaist.Clear();
        m_aThrottleScale.Clear();
        m_aThermalScale.Clear();
        super.Destroy();
    }

    protected float RW_HipAngle(IEntity mech)
    {
        BFA_MechMovementComponent drive = BFA_MechMovementComponent.Cast(mech.FindComponent(BFA_MechMovementComponent));
        if (drive && drive.UsesIndependentWalkerHip())
            return drive.GetIndependentHipYaw() + drive.GetWalkerDriveForwardOffsetDeg();
        return 0;
    }

    override protected void DrawRadar(IEntity mech, CGS_PilotHUDComponent cfg, float screenW, float screenH, bool visible)
    {
        // Move the entire scope, including contact projection, clear of the chase camera.
        vector camera[4];
        GetGame().GetWorld().GetCurrentCamera(camera);
        float offset = 0;
        if (vector.Dot(mech.GetOrigin() - camera[3], camera[2]) > 5)
            offset = Math.Clamp(screenW * 0.5 - 535, 0, 255);
        super.DrawRadar(mech, cfg, screenW - offset * 2, screenH, visible);
        float cx = screenW * 0.5 - offset;
        float cy = screenH - MARGIN - RADAR * 0.5;
        Show(m_wStrideDot, visible);
        Show(m_wScanPlate, visible);
        Place(m_wScanPlate, cx - 83, cy - 124);
        for (int i = 0; i < m_aScope.Count(); i++)
        {
            Show(m_aScope[i], visible);
            if (visible)
            {
                float dy = (i - 23.5) * 4;
                Place(m_aScope[i], cx - Math.Sqrt(9216 - dy * dy), cy + dy - 2);
            }
        }
        if (!visible) return;
        float leg = RW_HipAngle(mech) * Math.DEG2RAD;
        Place(m_wStrideDot, cx + 40 * Math.Sin(leg) - 3, cy - 40 * Math.Cos(leg) - 3);

        float range = cfg.m_fRadarRange;
        if (range <= 0) range = cfg.m_fSensorRange;
        m_wRadarCaption.SetText(string.Format("RADAR   %1 m", Math.Round(range)));
        Place(m_wRadarCaption, cx - 64, cy - 121);
    }

    override protected void DrawStatus(IEntity mech, float screenW, float screenH, float now, bool visible)
    {
        super.DrawStatus(mech, screenW, screenH, now, visible);
        float cx = screenW * 0.5;
        float cy = screenH * 0.5;
        float root = mech.GetYawPitchRoll()[0];
        CGS_TorsoTwistComponent joint = CGS_TorsoTwistComponent.Find(mech);
        float twist = 0;
        if (joint) twist = joint.GetTwist();
        float upper = WrapMWHeading(root + twist);
        for (int mark = 0; mark < m_aTapeTicks.Count(); mark++)
        {
            if ((mark + (int)Math.Round(upper / 5.0)) % 3 == 0)
                Size(m_aTapeTicks[mark], 3, 10);
            else
                Size(m_aTapeTicks[mark], 2, 6);
        }
        float hip = RW_HipAngle(mech);
        float relative = ShortMWAngle(twist, hip);
        float span = Math.Min(screenW * 0.65, MW_TAPE_WIDTH);
        Size(m_wBridge, span + 52, 90);
        Place(m_wBridge, cx - span * 0.5 - 26, 10);
        Place(m_wHeading, cx - 45, 18);
        m_wHeading.SetText(string.Format("HDG %1", RW_Bearing(upper)));
        Place(m_wHipBearing, cx - span * 0.5, 24);
        BFA_MechMovementComponent chassis = BFA_MechMovementComponent.Cast(mech.FindComponent(BFA_MechMovementComponent));
        string chassisLabel = "LEGS";
        if (chassis && chassis.GetLocomotionMode() == 1) chassisLabel = "TRACKS";
        if (chassis && chassis.GetLocomotionMode() == 2) chassisLabel = "HULL";
        m_wHipBearing.SetText(chassisLabel + "  " + RW_Bearing(root + hip));
        BFA_MechAimComponent aim = BFA_MechAimComponent.Cast(mech.FindComponent(BFA_MechAimComponent));
        Show(m_wBearingTick, false);
        Show(m_wBearingText, false);
        Show(m_wTargetReadout, false);
        Show(m_wRangePlate, false);

        if (aim)
        {
            vector point = mech.CoordToParent(aim.GetAimLocalPointForStation(m_sHudStation));
            vector ray = point - mech.GetOrigin();
            if (ray.LengthSq() > 1)
            {
                float bearing = WrapMWHeading(Math.Atan2(ray[0], ray[2]) * Math.RAD2DEG);
                float delta = ShortMWAngle(upper, bearing);
                Show(m_wBearingTick, Math.AbsFloat(delta) <= 90);
                Place(m_wBearingTick, cx + delta * span / 180 - 2, 50);
                Show(m_wBearingText, true);
                Place(m_wBearingText, cx + span * 0.5 - 110, 22);
                m_wBearingText.SetText(string.Format("AIM  %1", RW_Bearing(bearing)));
                Show(m_wTargetReadout, true);
                Show(m_wRangePlate, true);
                Place(m_wRangePlate, cx + 43, cy + 31);
                Place(m_wTargetReadout, cx + 52, cy + 33);
                m_wTargetReadout.SetText(string.Format("%1 m", Math.Round(ray.Length())));
            }
        }
        float radius = Math.Clamp(screenH / 920.0, 0.6, 1.0) * 136;
        float side = radius * 1.28;
        float arcY = cy + radius + 22;
        for (int i = 0; i < 37; i++)
        {
            float a = (i - 18) * 5 * Math.DEG2RAD;
            Place(m_aWaist[i], cx + Math.Sin(a) * 110 - 2, arcY + Math.Cos(a) * 32);
        }
        float angle = Math.Clamp(relative, -90, 90) * Math.DEG2RAD;
        Place(m_wWaistDot, cx + Math.Sin(angle) * 110 - 5, arcY + Math.Cos(angle) * 32 - 3);
        string legText = "CENTER";
        if (relative > 0.5) legText = string.Format("R %1", Math.Round(relative));
        if (relative < -0.5) legText = string.Format("L %1", Math.Round(-relative));
        Place(m_wCourse, cx - 88, arcY - 3);
        Place(m_wWeaponAimLegend, cx - 72, arcY);
        Show(m_wWeaponAimLegend, true);
        m_wWeaponAimLegend.SetText(chassisLabel + "  " + legText);
        BFA_MechControllerComponent pilot = BFA_MechControllerComponent.Cast(mech.FindComponent(BFA_MechControllerComponent));
        float throttle = 0;
        if (chassis && chassis.GetLocomotionMode() != 0) throttle = chassis.GetForwardInput();
        else if (pilot) throttle = pilot.GetWalkerThrottle();
        CGS_MechHeatComponent reactor = CGS_MechHeatComponent.Find(mech);
        float heat = 0;
        if (reactor) heat = Math.Clamp(reactor.GetHeat01(), 0, 1);
        Color thermal = m_Cyan;
        if (heat > 0.74) thermal = m_Amber;
        if (heat >= 0.9 || (reactor && reactor.IsOverheated())) thermal = m_Danger;
        for (int n = 0; n < 20; n++)
        {
            float y = cy + 73 - n * 8;
            ImageWidget bar = m_aThrottleScale[n];
            Place(bar, cx - side - 24, y);
            Tint(bar, m_Idle);
            if (n < Math.AbsFloat(throttle) * 20) Tint(bar, m_Amber);
            ImageWidget temp = m_aThermalScale[n];
            Place(temp, cx + side + 5, y);
            Tint(temp, m_Idle);
            if (n < heat * 20) Tint(temp, thermal);
        }
        Place(m_wPort, cx - side - 178, cy - 31);
        Place(m_wStarboard, cx + side + 28, cy - 17);
        Place(m_wDriveText, cx - side - 164, cy - 28);
        Place(m_wVelocity, cx - side - 164, cy + 1);
        m_wVelocity.SetText(string.Format("%1 KM/H", Math.Round(BFA_MechHUD.GetSpeed(mech) * 3.6)));
        Place(m_wPowerText, cx + side + 40, cy - 14);
        m_wDriveText.SetText(string.Format("THR  %1", Math.Round(throttle * 100)) + "%");
        m_wPowerText.SetText(string.Format("HEAT  %1", Math.Round(heat * 100)) + "%");
        Tint(m_wPowerText, thermal);
        bool warning = reactor && (reactor.IsShutDown() || reactor.IsOverheated() || heat >= 0.9);
        Show(m_wAlert, warning);
        if (warning)
        {
            Place(m_wAlert, cx - 102, cy - radius - 62);
            string alert = "HEAT CRITICAL";
            if (reactor.IsShutDown()) alert = "REACTOR OFFLINE";
            m_wAlert.SetText(alert);
            m_wAlert.SetOpacity(0.78 + 0.22 * Math.Sin(now * 7));
        }
    }

    protected int RW_Bearing(float yaw)
    {
        int degrees = Math.Round(WrapMWHeading(yaw));
        return degrees % 360;
    }

    override protected void DrawArmor(IEntity mech, float screenW, float screenH)
    {
        if (m_pPartData) m_pPartData.Poll(mech);
        float x = 28;
        float y = screenH - 226;
        Place(m_wArmorPanel, x, y);
        Size(m_wArmorPanel, 378, 198);
        Place(m_wArmorEdge, x, y);
        Place(m_wArmorTitle, x + 14, y + 12);
        Size(m_wArmorTitle, 335, 25);
        m_wArmorTitle.SetText("STRUCTURAL INTEGRITY");
        Show(m_wFrontLabel, false);
        Show(m_wRearLabel, false);
        Show(m_wHeatTrack, false);
        Show(m_wHeatFill, false);
        foreach (CGS_MWReferenceDollPart part : m_aDollParts)
        {
            Show(part.m_wCell, part.m_iView == 0);
            if (part.m_iView != 0) continue;
            Place(part.m_wCell, x + 18 + part.m_fX * 1.52, y + 46 + part.m_fY * 1.52);
            Size(part.m_wCell, part.m_fW * 1.52, part.m_fH * 1.52);
            Tint(part.m_wCell, m_Idle);
            if (m_pPartData && m_pPartData.HasPart(part.m_iSection))
                Tint(part.m_wCell, MWHealthColor(m_pPartData.PartHealth(part.m_iSection), m_pPartData.PartDead(part.m_iSection)));
        }
        float hull = BFA_MechHUD.GetHealth01(mech);
        Place(m_wArmorValue, x + 155, y + 48);
        Size(m_wArmorValue, 216, 30);
        m_wArmorValue.SetText("HULL   --");
        if (hull >= 0) m_wArmorValue.SetText(string.Format("HULL   %1", Math.Round(hull * 100)) + "%");
        Place(m_wHullTrack, x + 155, y + 85);
        Place(m_wHullFill, x + 155, y + 85);
        Size(m_wHullTrack, 202, 7);
        Size(m_wHullFill, Math.Max(1, hull * 202), 7);
        Show(m_wHullFill, hull > 0);
        Tint(m_wHullFill, MWHealthColor(hull, hull <= 0));
        Place(m_wHeatSpeed, x + 155, y + 106);
        BFA_MechMovementComponent lift = BFA_MechMovementComponent.Cast(mech.FindComponent(BFA_MechMovementComponent));
        if (lift && lift.GetLocomotionMode() == 2)
        {
            string mode = "SKIM";
            if (lift.RW_HoldingAltitude()) mode = "HOLD";
            m_wHeatSpeed.SetText(string.Format("%1   %2 M", mode, Math.Round(lift.RW_GetHoverClearance() * 10) / 10.0));
        }
        else
            m_wHeatSpeed.SetText(string.Format("SPD    %1 KM/H", Math.Round(BFA_MechHUD.GetSpeed(mech) * 3.6)));
        int maximum;
        int charges = BFA_MechHUD.GetPointDefenseCharges(mech, maximum);
        int jets = BFA_MechHUD.GetJumpJetCharges(mech);
        string systems;
        m_wSystems.SetColor(m_Cyan);
        if (charges >= 0) systems = string.Format("AMS %1/%2  ", charges, maximum);
        if (jets >= 0) systems += string.Format("JETS %1", jets);
        CGS_MechLegStatus legs = CGS_MechLegStatus.Get(mech);
        if (legs && !legs.m_bIgnored && legs.m_iDestroyed > 0) systems = "LEG DESTROYED";
        if (legs && !legs.m_bIgnored && legs.IsImmobile()) systems = "IMMOBILE";
        if (lift && m_pPartData)
        {
            float leftDrive = m_pPartData.PartHealth(CGS_EMechHudSection.LEFT_LEG);
            float rightDrive = m_pPartData.PartHealth(CGS_EMechHudSection.RIGHT_LEG);
            if (lift.GetLocomotionMode() != 0)
            {
                leftDrive = lift.CGS_DrivePartHealth(false);
                rightDrive = lift.CGS_DrivePartHealth(true);
            }
            if (leftDrive >= 0 && rightDrive >= 0 && Math.Min(leftDrive, rightDrive) < 0.999)
            {
                string unit = "LEG";
                if (lift.GetLocomotionMode() == 1) unit = "TRACK";
                if (lift.GetLocomotionMode() == 2) unit = "FAN";
                m_wSystems.SetColor(m_Amber);
                systems = unit + " L" + Math.Ceil(leftDrive * 100).ToString() + "% R" + Math.Ceil(rightDrive * 100).ToString() + "%";
                if (leftDrive == 0 || rightDrive == 0)
                {
                    m_wSystems.SetColor(m_Danger);
                    string sideOut = "LEFT";
                    if (rightDrive == 0) sideOut = "RIGHT";
                    systems = sideOut + " " + unit + " OUT";
                    if (leftDrive == 0 && rightDrive == 0) systems = "IMMOBILE";
                }
            }
        }
        if (BFA_MechHUD.IsSwapping(mech)) systems = "SWAPPING LOADOUT";
        Place(m_wSystems, x + 155, y + 145);
        m_wSystems.SetText(systems);
    }

    override protected void DrawWeapons(IEntity mech, float screenW, float screenH)
    {
        // The reference HUD creates widgets during Build(). Hide all of its
        // weapon-list widgets, including the NO WEAPONS FITTED fallback.
        // No call to super.DrawWeapons: RW_MechCombatHUD is the sole weapon
        // panel owner while the Warfare addon is loaded.
        // The bore markers still need the actual modules when the stock list is hidden.
        m_aMWWeapons.Clear();
        BFA_MechCoreComponent core = BFA_MechCoreComponent.Cast(mech.FindComponent(BFA_MechCoreComponent));
        if (core && core.CanStationAim(m_sHudStation))
            BFA_MechHUD.GetStationWeapons(mech, m_sHudStation, core.GetSelectedWeaponGroup(m_sHudStation), m_aMWWeapons);
        Show(m_wWeaponPanel, false);
        Show(m_wWeaponTitle, false);
        Show(m_wWeaponMode, false);

        for (int i = 0; i < m_aWeaponNames.Count(); i++)
            Show(m_aWeaponNames[i], false);
        for (int j = 0; j < m_aWeaponAmmo.Count(); j++)
            Show(m_aWeaponAmmo[j], false);
    }
}
