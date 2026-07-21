# uGfxMask

Vehicle-side graphics mask for MOOS-IvP. While a boolean mask variable is
true, uGfxMask repeatedly erases a configured list of viewer graphic labels;
while false, it is completely silent and the graphics' owners redraw them.

Built for one job in the MCTF operator-control stack — hiding
`BHV_StationKeep`'s rings on boats under Xbox teleop — but deliberately
generic: a trigger variable, a label list, and an erase rate, with no
knowledge of station-keeping, teleop, or MCTF. Any behavior's orphaned
graphics on any overridden boat can be masked with config alone.

Author: Tyler Errico, West Point Robotics Research Center

---

## Why this app exists (two facts, both learned the hard way)

**1. pMarineViewer stores geo shapes per SOURCE community.** This is what
powers the source filtering in the GeoAttrs panel. A graphic posted by a
vehicle's helm arrives at the viewer filed under that vehicle's community. An
erase posted from the shoreside community — even with a byte-perfect label
match, delivered and honored — lands in the *shoreside* shape map and removes
nothing. **No shoreside app can ever erase a vehicle-posted graphic.** The
erase must originate on the vehicle so it bridges up under the right
community. (Diagnosed after four rounds of label-tuning a shoreside erase
that could never have worked.)

**2. An override-parked helm orphans its behaviors' viewables.** Behaviors
erase their own graphics on a running→idle transition. `MOOS_MANUAL_OVERRIDE`
parks pHelmIvP, and a parked helm never iterates behaviors — the transition
never runs, and the last-drawn graphic sits on the viewer for the entire
teleop period with its owner asleep.

Ordinary MOOS apps keep running under override — only the helm parks — which
is what makes a vehicle-side janitor viable exactly when it's needed.

## What it does

1. Subscribes to one boolean (`mask_var`, default `XBOX_DRIVEN` — raised by
   uXboxJoystick when it acquires this boat, dropped at release) plus
   `NAV_X/NAV_Y` for erase coordinates.
2. While the mask is **true**: posts full-spec `active=false` erases for
   every configured label, on both `VIEW_POLYGON` and `VIEW_CIRCLE`, at
   `erase_hz` (default 2 Hz). Erases for labels or variables never drawn are
   harmless.
3. While the mask is **false**: does nothing, draws nothing, ever. When the
   owner behavior re-engages (e.g. `station_hold` after a teleop release), it
   redraws its own graphics and the mask stays out of the way.

The erase **repeats** rather than firing once on the mask's rising edge,
deliberately: the mask and the helm override arrive at the boat in the same
pShare batch, so the not-yet-parked behavior can repaint once behind an
edge-triggered erase. A steady low rate wins that race within one period.

Net operator semantics in the MCTF stack: station rings visible only on
boats **not** under stick control, vanishing within ~0.5 s of acquire and
reappearing at the new station point on release.

## Example config

Run `uGfxMask -e` for the authoritative block.

```
ProcessConfig = uGfxMask
{
  AppTick   = 4
  CommsTick = 4

  // Boolean trigger. Erasing runs while this reads true.
  mask_var = XBOX_DRIVEN

  // Labels to erase, $V = this vehicle's community name.
  // Defaults shown (BHV_StationKeep's two rings, verified labels
  // for this tree). Setting this REPLACES the defaults.
  labels = $V:station-keep-in, $V:station-keep-out

  // Erase repetition rate while masked.
  erase_hz = 2.0
}
```

## Interface

Subscribes: `<mask_var>` (bool), `NAV_X`, `NAV_Y`.
Publishes: `VIEW_POLYGON` / `VIEW_CIRCLE` erases (`active=false`), which
bridge to the viewer under **this vehicle's** community via the standard
node-broker `VIEW_*` bridges.

## Integration (MCTF stack)

1. Vehicle meta: `Run = uGfxMask @ NewConsole = false` + the config block
   above (defaults suffice).
2. Shoreside `uFldShoreBroker`: `qbridge = XBOX_DRIVEN` so uXboxJoystick's
   `XBOX_DRIVEN_<VNAME>` posts reach the boat as the bare mask variable.
3. uXboxJoystick (hold mode) raises/drops the mask at acquire/release
   automatically — no further wiring.

## Verifying / troubleshooting

- Appcast shows `Mask var`, `Masked`, a climbing `Erases` counter, and the
  fully expanded label list. `Masked: false, Erases: 0` while the boat is
  being driven means the mask variable never arrived — **check the
  `XBOX_DRIVEN` qbridge first, then relaunch** (nsplug regenerates `targ_`
  files at launch; editing the meta while running does nothing).
- Rings persist while `Masked: true` and Erases is climbing → wrong labels
  for your tree. Scope on the *vehicle's* DB (clean of shoreside app
  traffic): `uXMS targ_<boat>.moos VIEW_POLYGON` while it station-holds; the
  spec self-identifies (`source=<vname>:station_hold`) and shows the exact
  `label=`. Set the `labels` param to match. Config-only, no rebuild.
- Reusing for other graphics: any behavior whose viewables get orphaned
  under override can be masked — add its labels, or run a second uGfxMask
  instance under an alias with a different `mask_var` if the trigger
  condition differs.

## Build

Drop the folder into the mission tree's `src/` alongside the other apps;
standard CMake pattern (links `apputil`, `mbutil`). No geometry or contacts
dependencies — erase specs are hand-built strings.
