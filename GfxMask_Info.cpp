/*****************************************************************/
/*    NAME: Tyler Errico                                         */
/*    ORGN: West Point Robotics Research Center                  */
/*    FILE: GfxMask_Info.cpp                                     */
/*    DATE: 2026                                                 */
/*****************************************************************/

#include <cstdlib>
#include <iostream>
#include "GfxMask_Info.h"
#include "ColorParse.h"
#include "ReleaseInfo.h"

using namespace std;

//----------------------------------------------------------------
// Procedure: showSynopsis

void showSynopsis()
{
  blk("SYNOPSIS:                                                       ");
  blk("------------------------------------                            ");
  blk("  uGfxMask is a VEHICLE-side graphics mask: while a boolean     ");
  blk("  mask variable is true it repeatedly erases a configured list  ");
  blk("  of viewer graphic labels; while false it is silent and the    ");
  blk("  graphics' owners redraw them.                                 ");
  blk("                                                                ");
  blk("  It exists because pMarineViewer stores geo shapes PER SOURCE  ");
  blk("  COMMUNITY: an erase posted shoreside can never remove a       ");
  blk("  vehicle-posted graphic, however perfect the label match. And  ");
  blk("  the owner behavior cannot clean up during teleop, because a   ");
  blk("  MOOS_MANUAL_OVERRIDE-parked helm never iterates behaviors --  ");
  blk("  the running->idle transition that would erase the viewable    ");
  blk("  never runs. Erases posted HERE bridge up under this vehicle's ");
  blk("  community and land in the correct per-source shape map.       ");
  blk("                                                                ");
  blk("  Default config masks BHV_StationKeep's two rings while        ");
  blk("  XBOX_DRIVEN is true (raised by uXboxJoystick on acquire),     ");
  blk("  giving the operator 'rings only on uncontrolled boats'.       ");
}

//----------------------------------------------------------------
// Procedure: showHelpAndExit

void showHelpAndExit()
{
  blk("                                                                ");
  blu("=============================================================== ");
  blu("Usage: uGfxMask file.moos [OPTIONS]                              ");
  blu("=============================================================== ");
  blk("                                                                ");
  showSynopsis();
  blk("                                                                ");
  blk("Options:                                                        ");
  mag("  --alias","=<ProcessName>                                      ");
  blk("      Launch uGfxMask with the given process name.              ");
  mag("  --example, -e                                                 ");
  blk("      Display example MOOS configuration block.                 ");
  mag("  --help, -h                                                    ");
  blk("      Display this help message.                                ");
  mag("  --interface, -i                                               ");
  blk("      Display MOOS publications and subscriptions.              ");
  mag("  --version,-v                                                  ");
  blk("      Display release version of uGfxMask.                      ");
  blk("                                                                ");
  exit(0);
}

//----------------------------------------------------------------
// Procedure: showExampleConfigAndExit

void showExampleConfigAndExit()
{
  blk("                                                                ");
  blu("=============================================================== ");
  blu("uGfxMask Example MOOS Configuration                              ");
  blu("=============================================================== ");
  blk("                                                                ");
  blk("ProcessConfig = uGfxMask                                        ");
  blk("{                                                               ");
  blk("  AppTick   = 4                                                 ");
  blk("  CommsTick = 4                                                 ");
  blk("                                                                ");
  blk("  // Boolean trigger. Erasing runs while this reads true.       ");
  blk("  mask_var = XBOX_DRIVEN                                        ");
  blk("                                                                ");
  blk("  // Labels to erase, $V = this vehicle's community name.       ");
  blk("  // Defaults shown (BHV_StationKeep's two rings). Setting      ");
  blk("  // this REPLACES the defaults.                                ");
  blk("  labels = $V:station-keep-in, $V:station-keep-out              ");
  blk("                                                                ");
  blk("  // Erase repetition rate while masked. Repetition (not a      ");
  blk("  // one-shot) is deliberate: the mask and the helm override    ");
  blk("  // arrive together, so the not-yet-parked behavior can        ");
  blk("  // repaint once behind an edge-triggered erase.               ");
  blk("  erase_hz = 2.0                                                ");
  blk("}                                                               ");
  blk("                                                                ");
  exit(0);
}

//----------------------------------------------------------------
// Procedure: showInterfaceAndExit

void showInterfaceAndExit()
{
  blk("                                                                ");
  blu("=============================================================== ");
  blu("uGfxMask INTERFACE                                               ");
  blu("=============================================================== ");
  blk("                                                                ");
  blk("SUBSCRIPTIONS:                                                  ");
  blk("------------------------------------                            ");
  blk("  <mask_var>      (bool; default XBOX_DRIVEN, qbridged from     ");
  blk("                   uXboxJoystick's XBOX_DRIVEN_<VNAME>)         ");
  blk("  NAV_X / NAV_Y   (coordinates for full-spec erases)            ");
  blk("                                                                ");
  blk("PUBLICATIONS:                                                   ");
  blk("------------------------------------                            ");
  blk("  VIEW_POLYGON    (active=false erases, one per label, at       ");
  blk("  VIEW_CIRCLE      erase_hz while masked; bridged up under      ");
  blk("                   THIS vehicle's community so they land in     ");
  blk("                   the viewer's correct per-source shape map)   ");
  blk("                                                                ");
  exit(0);
}

//----------------------------------------------------------------
// Procedure: showReleaseInfoAndExit

void showReleaseInfoAndExit()
{
  showReleaseInfo("uGfxMask", "gpl");
  exit(0);
}
