# graybox-scene v1

[Full PLACEHOLDER scene](../scenes/placeholder.json). Files are UTF-8 JSON,
at most 10 MiB and 128 nested levels. Duplicate keys, non-finite numbers,
malformed Unicode and trailing input are errors. Unknown fields warn unless
`--strict` is used. No scene field names an external file.

```json
{
  "format": "graybox-scene", "version": 1, "name": "study",
  "objects": [{"id": "cube", "type": "box", "color": "#e88945"}],
  "shots": [{"name": "Front", "frames": 24,
             "camera": {"position": [0, 1, 4], "target": [0, 0, 0]}}]
}
```

## Root

| Field | Type and constraints | Default |
| --- | --- | --- |
| `format` | string `graybox-scene` | required |
| `version` | integer 1 | required |
| `name` | nonempty string `[a-z0-9-]+` | required |
| `settings` | object below | `{}` |
| `palette` | map of names to `#rrggbb` literals | `{}` |
| `objects` | array, may be empty | required |
| `shots` | nonempty array in cut order, total at most 600 seconds | required |

Meters, Y up, right-handed. A vector is an array of three finite numbers.
Unless otherwise stated, numbers and vector components are in [-1000000,
1000000]; positive geometry values are at least 0.000001. Colors are strings,
either hexadecimal `#rrggbb` or a palette key. All angles are degrees.

## Settings

| Field | Type / range | Default |
| --- | --- | --- |
| `width`, `height` | integer pixels, 16-4096 each | 1920, 1080 |
| `fps` | integer 1-120 | 24 |
| `sensor_width_mm` | number 0.001-1000000 | 36 |
| `sky_top`, `sky_bottom` | colors | `#5c8bb4`, `#e0e8ec` |
| `ambient` | number 0-1, 1 disables directional contrast | 0.35 |
| `sun_direction` | nonzero vector toward light | `[-1,2,1]` |
| `fog` | object | `{}` |
| `fog.enabled` | boolean | false |
| `fog.start`, `fog.end` | nonnegative numbers, end greater than start | 10, 80 |
| `fog.color` | color | `#cedae1` |

## Objects

| Field | Type / range | Default |
| --- | --- | --- |
| `id` | unique nonempty string | required |
| `type` | `box`, `sphere`, `cylinder`, `capsule`, `plane`, `mannequin`, `group` | required |
| `size` | positive vector | `[1,1,1]` |
| `color` | color | `#a0a0a0` |
| `group` | `ground`, `set`, `prop`, `lead`, `secondary`, `crowd`, `fx` | `prop` |
| `parent` | existing object ID, no cycles | none |
| `transform` | object, applied in local space | `{}` |
| `transform.position` | vector | `[0,0,0]` |
| `transform.rotation` | vector, X then Y then Z | `[0,0,0]` |
| `transform.scale` | positive scalar or positive vector | 1 |
| `time_base` | `global` or `shot` | `global` |
| `keys` | transform key array | `[]` |
| `visible` | boolean, array of included 1-based shot numbers, or `{"except_shots":[3]}` | true |
| `parts` | mannequin-only object | `{}` |
| `parts.height` | positive number | 1.7 |
| `parts.head`, `parts.torso`, `parts.arms`, `parts.legs` | colors | object color |

Box size is full extents. Sphere size gives three radii. Cylinder and
capsule use `[radiusX,totalHeight,radiusZ]`; cap height is limited to half
the total. Plane uses X and Z lengths at Y=0. These primitives are centered
on the local origin. The mannequin stands at its origin, facing +Z; use
`parts.height` rather than `size`. A group contributes no triangles. Scale,
rotate, then translate; parent transforms and visibility apply to children.
The evaluated scene is limited to one million triangles per frame.

## Shots and cameras

| Field | Type / range | Default |
| --- | --- | --- |
| `name` | nonempty string | required |
| `frames` | positive integer within total duration limit | required |
| `notes` | string displayed by `info`, not rendered | empty |
| `camera` | object | required |
| `camera.position`, `camera.target` | distinct vectors at each frame | required |
| `camera.lens_mm` | number 5-300 | 35 |
| `camera.roll_deg` | number around viewing direction | 0 |
| `camera.keys` | camera key array | `[]` |

Each shot starts at local frame 0. Cuts are hard. Horizontal field of view
is `2*atan(sensor_width_mm/(2*lens_mm))`; the near plane is 0.05 meters.

## Keyframes

`frame` is a required integer, strictly increasing within each key array.
Camera keys are shot-local (0 through `frames - 1`). Global object keys use
0 through total frames minus one. Shot-local object tracks restart on every
cut; their keys must fit the longest shot. Shorter shots use a prefix.

Transform keys may specify `position`, `rotation`, `scale`; camera keys
may specify `position`, `target`, `lens_mm`, `roll_deg`. Types and ranges
match the base fields. Every channel interpolates independently, holds
its nearest keyed endpoint outside the keyed range and uses its base value
if never keyed. Angles interpolate numerically without wraparound.

`ease` is an optional string on the **arrival key**. For segment fraction
`t` in [0,1], use `linear` (default, t), `smooth` (3t^2-2t^3), `hold`
(step at arrival), `ease_in` (t^2) or `ease_out` (2t-t^2).
