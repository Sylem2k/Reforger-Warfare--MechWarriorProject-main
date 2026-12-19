// The two broad-foot Gravemarch walkers should step over a small isolated
// projection without lifting both feet. Keep continuous surfaces and steps.
modded class BFA_MechMovementComponent
{
 protected bool m_RWCheckingPad;

 override protected bool SampleSupportGround(out float supportY)
 {
  IEntity frame = GetOwner();
  if (frame && frame.GetPrefabData() && GetLocomotionMode() == 0)
  {
   string path = frame.GetPrefabData().GetPrefabName();
   m_RWCheckingPad = path.Contains("Assault_Gravemarch_Gun.et") || path.Contains("Assault_Gravemarch_Missile.et");
  }
  bool ok = super.SampleSupportGround(supportY);
  m_RWCheckingPad = false;
  return ok;
 }

 override protected bool TraceGroundBelow(vector worldPos, out float groundY)
 {
  if (!super.TraceGroundBelow(worldPos, groundY)) return false;
  if (!m_RWCheckingPad) return true;

  // Only sample neighbours on low objects. Terrain and elevated decks
  // take the usual single trace. Never lower a ledge supported on one side.
  float rise = groundY - GetOwner().GetWorld().GetSurfaceY(worldPos[0], worldPos[2]);
  if (rise < 0.09 || rise > 0.65) return true;
  float left, right;
  vector span = GetOwner().GetTransformAxis(0) * 0.45;
  if (!super.TraceGroundBelow(worldPos - span, left) || left >= groundY - 0.08) return true;
  if (!super.TraceGroundBelow(worldPos + span, right) || right >= groundY - 0.08) return true;
  if (Math.AbsFloat(left - right) <= 0.12) groundY = Math.Max(left, right);
  return true;
 }
}
