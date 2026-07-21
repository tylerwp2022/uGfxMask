/*****************************************************************/
/*    NAME: Tyler Errico                                         */
/*    ORGN: West Point Robotics Research Center                  */
/*    FILE: GfxMask.cpp                                          */
/*    DATE: 2026                                                 */
/*****************************************************************/

#include "MBUtils.h"
#include "GfxMask.h"

using namespace std;

//---------------------------------------------------------------
// Constructor

GfxMask::GfxMask()
{
  m_mask_var = "XBOX_DRIVEN";

  // Default labels: BHV_StationKeep's two rings, $V = community.
  // (Ground truth for this tree: radial VIEW_POLYGONs labeled
  // <vname>:station-keep-in / -out.)
  m_labels.push_back("$V:station-keep-in");
  m_labels.push_back("$V:station-keep-out");

  m_erase_hz = 2.0;

  m_masked      = false;
  m_nav_x       = 0;
  m_nav_y       = 0;
  m_last_erase  = 0;
  m_erase_count = 0;
}

//---------------------------------------------------------------
// Procedure: OnNewMail

bool GfxMask::OnNewMail(MOOSMSG_LIST &NewMail)
{
  AppCastingMOOSApp::OnNewMail(NewMail);

  MOOSMSG_LIST::iterator p;
  for(p=NewMail.begin(); p!=NewMail.end(); p++) {
    CMOOSMsg &msg = *p;
    string key = msg.GetKey();

    if(key == m_mask_var)
      m_masked = (tolower(msg.GetString()) == "true");
    else if(key == "NAV_X")
      m_nav_x = msg.GetDouble();
    else if(key == "NAV_Y")
      m_nav_y = msg.GetDouble();
    else if(key != "APPCAST_REQ")
      reportRunWarning("Unhandled Mail: " + key);
  }
  return(true);
}

//---------------------------------------------------------------
// Procedure: OnConnectToServer

bool GfxMask::OnConnectToServer()
{
  registerVariables();
  return(true);
}

//---------------------------------------------------------------
// Procedure: Iterate()
//
// While masked, erase at m_erase_hz. The repetition (rather than
// a one-shot on the mask's rising edge) is deliberate: the mask
// and the helm override arrive in the same pShare batch, so the
// not-yet-parked owner behavior can repaint once behind an
// edge-triggered erase. A steady low rate wins that race within
// one period and costs a few tiny posts per second.

bool GfxMask::Iterate()
{
  AppCastingMOOSApp::Iterate();

  if(m_masked && ((MOOSTime() - m_last_erase) >= (1.0 / m_erase_hz))) {
    eraseLabels();
    m_last_erase = MOOSTime();
  }

  AppCastingMOOSApp::PostReport();
  return(true);
}

//---------------------------------------------------------------
// Procedure: OnStartUp()

bool GfxMask::OnStartUp()
{
  AppCastingMOOSApp::OnStartUp();

  STRING_LIST sParams;
  m_MissionReader.EnableVerbatimQuoting(false);
  if(!m_MissionReader.GetConfiguration(GetAppName(), sParams))
    reportConfigWarning("No config block found for " + GetAppName());

  STRING_LIST::iterator p;
  for(p=sParams.begin(); p!=sParams.end(); p++) {
    string orig  = *p;
    string line  = *p;
    string param = tolower(biteStringX(line, '='));
    string value = line;

    bool handled = false;
    if(param == "mask_var") {
      m_mask_var = toupper(value);
      handled = (value != "");
    }
    else if(param == "labels") {
      // Comma-separated; REPLACES the defaults when present.
      m_labels.clear();
      vector<string> svector = parseString(value, ',');
      for(unsigned int i=0; i<svector.size(); i++) {
        string label = stripBlankEnds(svector[i]);
        if(label != "")
          m_labels.push_back(label);
      }
      handled = (m_labels.size() > 0);
    }
    else if(param == "erase_hz")
      handled = setPosDoubleOnString(m_erase_hz, value);

    if(!handled)
      reportUnhandledConfigWarning(orig);
  }

  // Expand $V once: this app lives on exactly one vehicle, and
  // the community name is the same string the graphics' owner
  // (the helm) stamps into its labels.
  for(unsigned int i=0; i<m_labels.size(); i++)
    m_labels[i] = findReplace(m_labels[i], "$V",
                              tolower(m_host_community));

  registerVariables();
  return(true);
}

//---------------------------------------------------------------
// Procedure: registerVariables

void GfxMask::registerVariables()
{
  AppCastingMOOSApp::RegisterVariables();
  Register(m_mask_var, 0);
  Register("NAV_X", 0);
  Register("NAV_Y", 0);
}

//---------------------------------------------------------------
// Procedure: eraseLabels
//
// One full-spec active=false erase per label, on BOTH
// VIEW_POLYGON and VIEW_CIRCLE (extras for never-drawn labels or
// variables are harmless). Posted HERE, these bridge up to the
// viewer under THIS vehicle's community and therefore land in
// the correct per-source shape map -- the entire reason this app
// exists (see header).

void GfxMask::eraseLabels()
{
  string poly_base;
  poly_base += "pts={" + doubleToStringX(m_nav_x,2);
  poly_base += ","     + doubleToStringX(m_nav_y,2);
  poly_base += ":"     + doubleToStringX(m_nav_x+1,2);
  poly_base += ","     + doubleToStringX(m_nav_y,2);
  poly_base += ":"     + doubleToStringX(m_nav_x,2);
  poly_base += ","     + doubleToStringX(m_nav_y+1,2);
  poly_base += "}";

  string circ_base = "x=" + doubleToStringX(m_nav_x,2) +
                     ",y=" + doubleToStringX(m_nav_y,2) + ",radius=5";

  for(unsigned int i=0; i<m_labels.size(); i++) {
    Notify("VIEW_POLYGON", poly_base + ",label=" + m_labels[i] +
           ",active=false");
    Notify("VIEW_CIRCLE",  circ_base + ",label=" + m_labels[i] +
           ",active=false");
    m_erase_count += 2;
  }
}

//---------------------------------------------------------------
// Procedure: buildReport()
//
// Example appcast:
//
//   Mask var: XBOX_DRIVEN   Masked: true   Erases: 84
//   Labels: blue_two:station-keep-in, blue_two:station-keep-out

bool GfxMask::buildReport()
{
  m_msgs << "Mask var: " << m_mask_var;
  m_msgs << "   Masked: " << boolToString(m_masked);
  m_msgs << "   Erases: " << m_erase_count << endl;

  string labels;
  for(unsigned int i=0; i<m_labels.size(); i++) {
    if(i > 0)
      labels += ", ";
    labels += m_labels[i];
  }
  m_msgs << "Labels: " << labels << endl;

  return(true);
}
