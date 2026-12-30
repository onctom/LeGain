# LeGain user manual

## Getting started

Insert **LeGain** on a mono or stereo track, instrument bus or master bus. It
opens at its compact 512 × 512 size, active at **0.0 dB**: nothing is changed
until you move the knob or click it to bypass.

LeGain has one audio job: apply the same gain to every channel, from **−60 dB**
to **+60 dB**, with 0 dB at the top centre of the dial. Left and right always
receive one shared gain factor, so the stereo image never drifts.

The editor is one piece of brushed-steel hardware:

- **Rotary knob** — gain and bypass control.
- **Amber pilot lamp** — lit while LeGain is active, dark while bypassed.
- **Numeric readout** — current gain in dB, for example `+12.0`, `0.0` or
  `-60.0` (the printed **dB** legend sits below the knob).
- **Scale** — `-60` on the left, 0 at the top, `+60` on the right. The ivory
  pointer rotates 180° across the range, 1.5° per dB.

## The knob

### Adjust gain

Press on the knob and drag **up** to increase gain or **down** to decrease it.
The pointer and readout follow the drag in 0.1 dB steps. Dragging never changes
the active/bypass state.

The mouse wheel and the arrow keys also adjust gain. On the keyboard:

| Key | Change |
| --- | --- |
| `↑` / `→` | +1 dB |
| `↓` / `←` | −1 dB |
| `Shift` + arrow | 0.1 dB |
| `Page Up` | +6 dB |
| `Page Down` | −6 dB |
| `Home` | Reset to 0 dB |

### Activate and bypass

**Click the knob without dragging** to toggle LeGain between active processing
and bypass. A click that stays within the small movement tolerance never alters
the gain; if a few pixels of hand jitter were picked up, the original gain is
restored before bypass toggles. Once the pointer has travelled farther than that
tolerance the gesture is treated as a drag and bypass is left alone.

From the keyboard, `Space` or `Return` toggles active/bypass. With a host,
automate the **Active** parameter.

When bypassed:

- the amber pilot lamp fades out to dark glass;
- the numeric readout dims but continues to show the stored gain;
- the knob face dims;
- the audio fades over 6 ms to the untouched input and then passes dry audio
  through bit-for-bit.

You can still change the gain while bypassed. The readout and pointer update,
while the audio stays dry; the new gain takes effect when you activate LeGain
again.

## Audio behaviour

| Property | Value |
| --- | --- |
| Gain range | −60.0 dB to +60.0 dB |
| Step / displayed resolution | 0.1 dB |
| Default | 0.0 dB, active |
| Channels | Mono or stereo; one linked gain for all channels |
| Latency | 0 samples (no delay compensation needed) |
| Gain smoothing | Linear in dB over 20 ms |
| Bypass cross-fade | 6 ms wet/dry, then bit-exact dry |
| Processing | Sample-by-sample multiply; no allocation in the audio callback |

At +60 dB an input is multiplied by 1000; at −60 dB by 0.001; at 0 dB the gain
is exactly unity. The 20 ms gain ramp prevents zipper noise and clicks when you
drag, automate or recall a setting. Changing gain and bypass at the same time is
safe: the wet/dry cross-fade uses the current value of the gain ramp.

LeGain is a utility, not a limiter. Boosting a hot signal by up to +60 dB can
clip the next processor or converter; reduce gain or use a limiter after LeGain
when experimenting with large boosts.

## Editor size

LeGain opens in **reduced size mode at 512 × 512**, half the 1024 × 1024 artwork
size. Resize the plug-in window from the host in the usual way. The editor can
be set to any square size from **384 × 384** to **1024 × 1024**; a 1:1 aspect
ratio is locked so the circular knob and dial scale never distort.

At every size the knob, lamp, readout and scale are laid out in the original
1024 × 1024 artwork coordinates and scaled uniformly.

## Host integration

- **Gain** — float parameter, −60 dB to +60 dB, 0.1 dB step, default 0 dB. Host
  text uses a sign and unit, e.g. `+12.0 dB`, `0.0 dB`, `-60.0 dB`. Text such as
  `-6.5` or `+18 dB` is accepted when typed into a host value field.
- **Active** — boolean parameter, default on. Host text shows `Active` or
  `Bypassed`.
- Both parameters can be automated, and both are saved in the plug-in state.
  Bypass state is part of the host project, not a temporary UI-only toggle.
- A host reset or program load that writes `Gain = 0 dB` and `Active = on`
  returns the panel to its default appearance.
- The tooltip on the knob summarizes the current gain and bypass state, and the
  control is reachable with the usual focus and value interfaces.

## Tips

- Use **0 dB engaged** as a clean reference: the knob pointer is straight up
  and the amber lamp confirms the plug-in is in circuit.
- To return precisely to 0.0 dB, press `Home` (or automate **Gain**); a mouse
  click on the knob is reserved for bypass.
- To compare a boosted/cut signal with the original at the same stored gain,
  click the knob to toggle bypass rather than dragging back to 0 dB. The lamp
  and readout dimming tell you at a glance that you are hearing dry audio.
- At very small boost settings use 0.1 dB keyboard steps (`Shift` + arrow) for
  fine gain riding.
