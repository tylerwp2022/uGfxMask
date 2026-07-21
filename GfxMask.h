/*****************************************************************/
/*    NAME: Tyler Errico                                         */
/*    ORGN: West Point Robotics Research Center                  */
/*    FILE: GfxMask.h                                            */
/*    DATE: 2026                                                 */
/*                                                               */
/*  VEHICLE-SIDE graphics mask: while a boolean mask variable is */
/*  true, repeatedly erase a configured list of viewer graphic   */
/*  labels; while false, do nothing (their owners redraw them).  */
/*                                                               */
/*  WHY THIS MUST RUN ON THE VEHICLE                             */
/*  --------------------------------                             */
/*  pMarineViewer stores geo shapes PER SOURCE COMMUNITY (the    */
/*  basis of its GeoAttrs source filtering). A graphic posted by */
/*  a vehicle's helm arrives at the viewer keyed under that      */
/*  vehicle's community; an erase posted shoreside -- even with  */
/*  a byte-perfect label match -- lands in the SHORESIDE shape   */
/*  map and touches nothing. Discovered the hard way: shoreside  */
/*  erases of BHV_StationKeep's rings were delivered, correctly  */
/*  labeled, honored by the viewer... against the wrong map.     */
/*  Erases posted HERE bridge up with this vehicle's community   */
/*  and hit the right one.                                       */
/*                                                               */
/*  WHY THE OWNER CANNOT CLEAN UP ITSELF (the teleop case)       */
/*  ----------------------------------------------------        */
/*  Behaviors erase their viewables on a running->idle           */
/*  transition -- but MOOS_MANUAL_OVERRIDE parks the helm, and a */
/*  parked helm never iterates behaviors, so the transition      */
/*  never runs. The last-drawn graphic is orphaned on screen for */
/*  the whole teleop period. This app is the orphan collector:   */
/*  uXboxJoystick raises XBOX_DRIVEN when it takes this boat,    */
/*  and while it is up, the configured labels are erased at a    */
/*  low steady rate (beating the brief window where the not-yet- */
/*  parked behavior repaints once behind a one-shot erase). On   */
/*  release the mask drops, the re-engaged behavior redraws, and */
/*  the rings return -- exactly the "rings only on uncontrolled  */
/*  boats" semantics the operator wants.                         */
/*                                                               */
/*  DESIGN PHILOSOPHY                                            */
/*  -----------------                                            */
/*  Deliberately generic and dumb: a mask variable, a label      */
/*  list, an erase rate. No knowledge of station-keeping, teleop,*/
/*  or MCTF -- so it can mask any behavior's graphics in any     */
/*  future mission with config alone. Erases go out on both      */
/*  VIEW_POLYGON and VIEW_CIRCLE with full parseable specs;      */
/*  erases for labels/variables never drawn are harmless.        */
/*****************************************************************/

#ifndef GFX_MASK_HEADER
#define GFX_MASK_HEADER

#include <string>
#include <vector>
#include "MOOS/libMOOS/Thirdparty/AppCasting/AppCastingMOOSApp.h"

class GfxMask : public AppCastingMOOSApp
{
public:
  GfxMask();
  ~GfxMask() {}

protected: // Standard MOOSApp lifecycle
  bool OnNewMail(MOOSMSG_LIST &NewMail);
  bool Iterate();
  bool OnConnectToServer();
  bool OnStartUp();
  void registerVariables();
  bool buildReport();

protected: // Implementation
  void eraseLabels();

private: // Configuration
  std::string m_mask_var;      // boolean trigger, e.g. XBOX_DRIVEN
  std::vector<std::string> m_labels;  // expanded ($V -> community)
  double      m_erase_hz;      // erase repetition rate while masked

private: // State
  bool        m_masked;
  double      m_nav_x, m_nav_y;   // for full-spec erase coordinates
  double      m_last_erase;
  unsigned int m_erase_count;
};

#endif
