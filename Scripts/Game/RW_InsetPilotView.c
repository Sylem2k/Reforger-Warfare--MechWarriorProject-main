// The enclosed regular hulls show the instrument mesh only for the local first-person crew.
modded class BFA_MechControllerComponent
{
 protected IEntity m_InsetCab;
 override void OnPostInit(IEntity owner)
 {
  super.OnPostInit(owner);
  if (GetGame() && GetGame().InPlayMode())
   GetGame().GetCallqueue().CallLater(FindInsetCab,100,false);
 }
 protected void FindInsetCab()
 {
  IEntity root=GetOwner();
  if (!root) return;
  SlotManagerComponent sm=SlotManagerComponent.Cast(root.FindComponent(SlotManagerComponent));
  if (!sm) return;
  EntitySlotInfo slot=sm.GetSlotByName("Cockpit");
  if (!slot) return;
  IEntity cab=slot.GetAttachedEntity();
  if (!cab || !cab.GetPrefabData()) return;
  string path=cab.GetPrefabData().GetPrefabName();
  if (!path.Contains("Models/FlightDeck/FD_Gravemarch_") && !path.Contains("Models/FlightDeck/FD_Judiciar_") && !path.Contains("Models/FlightDeck/FD_Warden_") && !path.Contains("Models/FlightDeck/FD_Cricket_") && !path.Contains("Models/FlightDeck/FD_Hamer_Skimmer") && !path.Contains("Models/FlightDeck/FD_Prototype_01")) return;
  m_InsetCab=cab;
  UpdateInsetVisibility();
 }
 protected void UpdateInsetVisibility()
 {
  if (!m_InsetCab) return;
  if ((m_bLocalPilot || m_bCGSLocalCrewSeat) && CGS_IsLocalFirstPerson())
   m_InsetCab.SetFlags(EntityFlags.VISIBLE,false);
  else
   m_InsetCab.ClearFlags(EntityFlags.VISIBLE,false);
 }
 override void CGS_RefreshPilotExteriorMask()
 {
  super.CGS_RefreshPilotExteriorMask();
  if (!m_InsetCab) FindInsetCab();
  else UpdateInsetVisibility();
 }
 override protected void CGS_RestorePilotExteriorMask()
 {
  super.CGS_RestorePilotExteriorMask();
  if (m_InsetCab) m_InsetCab.ClearFlags(EntityFlags.VISIBLE,false);
 }
}


 // The regular pilot points and cab origins coincide. Apply the cab pose
 // after the seated animation restores the chassis-relative passenger pose.
modded class CGS_TorsoTwistComponent
{
 protected BaseCompartmentSlot m_RWFrameDriver;
 protected IEntity m_RWFrameSeatCab;

 override void OnPostInit(IEntity owner)
 {
  super.OnPostInit(owner);
  if (!GetGame() || !GetGame().InPlayMode() || !owner.GetPrefabData()) return;
  string frame = owner.GetPrefabData().GetPrefabName();
  if (!frame.Contains("Prefabs/Vehicles/Mech/Frames/") || frame.Contains("WarLord")) return;
  SetEventMask(owner, EntityEvent.POSTFRAME);
 }

 override void EOnPostFrame(IEntity owner, float timeSlice)
 {
  if (!m_RWFrameSeatCab || !m_RWFrameDriver)
  {
   SlotManagerComponent slots = SlotManagerComponent.Cast(owner.FindComponent(SlotManagerComponent));
   BaseCompartmentManagerComponent mgr = BaseCompartmentManagerComponent.Cast(owner.FindComponent(BaseCompartmentManagerComponent));
   if (!slots || !mgr) return;
   EntitySlotInfo slot = slots.GetSlotByName("Cockpit");
   if (!slot || !slot.GetAttachedEntity()) return;
   IEntity cab = slot.GetAttachedEntity();
   if (!cab.GetPrefabData() || !cab.GetPrefabData().GetPrefabName().Contains("Models/FlightDeck/FD_")) return;
   m_RWFrameSeatCab = cab;
   array<BaseCompartmentSlot> seats = {};
   mgr.GetCompartments(seats);
   foreach (BaseCompartmentSlot seat : seats)
   {
    if (!PilotCompartmentSlot.Cast(seat)) continue;
    m_RWFrameDriver = seat;
    break;
   }
   if (!m_RWFrameDriver) return;
  }
  IEntity pilot = m_RWFrameDriver.GetOccupant();
  if (!pilot || pilot.GetParent() != owner) return;
  vector pose[4];
  m_RWFrameSeatCab.GetLocalTransform(pose);
  pilot.SetLocalTransform(pose);
  pilot.Update();
 }
}
