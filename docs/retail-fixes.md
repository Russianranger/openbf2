# Selected upstream fixes in the Android port

These entries document intentionally adopted upstream fixes. They are not new
claims of binary reconstruction by this port.

## AI control-point queries reject missing IDs

Ported together from kr4uzi/OpenBF2 [ba753e4b](https://github.com/kr4uzi/OpenBF2/commit/ba753e4bb3c8fad65e920d8f7e949624a49665a1)
and [1eb842a1](https://github.com/kr4uzi/OpenBF2/commit/1eb842a14f15ef5ade936030e58c085a3cae0552).
The upstream report identifies Highway Tampa singleplayer strategic areas that
refer to control-point IDs absent from the loaded layer.

The engine now returns neutral ownership, zero capture progress and cleared
position/radius/active outputs for an absent ID. `getControlPointInfo` returns
whether the ID exists; its `active` output continues to report capture eligibility.
Rebuild the engine and AIDLL together. This internal semantic change adds no
virtual slots, layout changes or network fields.

Before initialization, AIDLL removes invalid control-point areas, their name and
category entries, neighbor references and waypoints. It compacts surviving indices
and guards empty strategic rosters. Fixed-team bases and explicitly bounded areas
remain valid. The change does not invent terrain, navmesh content or replacement
control points.

`bf2_control_point_lookup_check` exercises the production query/filter bodies with
typed bounded collaborators. This does not establish successful loading or play
for every malformed authored map.

## Radio messages consume one allowance

Ported from [7808f10f](https://github.com/kr4uzi/OpenBF2/commit/7808f10f851a89da4ead8f67c0ff3aa4c050ef27)
and [d9260b20](https://github.com/kr4uzi/OpenBF2/commit/d9260b20b4cd22a41ca80261c970e9dc1a52414b).
Local-human messages are already charged at submission; the relay recognizes
their low-byte ID of255. Bot submissions check their existing block while the
relay charges the accepted message once. Ordinary remote-human accounting,
configured limits and bypass policy remain intact.

See [hosted play integration](upstream-hosted-play.md) for the related commander,
squad-request and end-of-round changes and focused validation commands.
