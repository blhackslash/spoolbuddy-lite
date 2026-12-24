"""SpoolBuddy lite case: NFC reader and scale for a filament spool lying flat.

Printed parts:
  Base      holds the ESP32, the HX711 and the fixed (wire) end of the load cell
  Deck      closes the base and carries the PN532 right under the platform
  Platform  is screwed to the free end of the load cell and carries the spool
  Hub       centres the spool; a separate part, so it can suit other spools
  Feet      six TPU feet, pressed into the base, so it doesn't turn with the spool

Only the platform touches the load cell's free end; it clears the deck all round.
The ESP32 is screwed to four posts, the PN532 slides into rails, and the HX711 drops
into a holder, where hot glue can fix it.

Board sizes and the load cell's hole positions (M4, about 5 and 15 mm from each
end) are measured, but only roughly, so the cell's screws sit in long slots.
Everything is modelled in its assembled position (floor at z = 0, spool axis at
x = y = 0) and turned into print orientation for the export. Dimensions in mm.
"""

from copy import copy
from math import cos, radians, sin
from pathlib import Path

from build123d import *

# --- 1. PARAMETERS ---
# Electronics (length x width x thickness)
esp_l, esp_w = 52.0, 28.0       # 30-pin ESP32, USB on a short edge
esp_hole_l, esp_hole_w = 47.0, 23.0     # distances between its mounting holes
hx_l, hx_w = 24.0, 16.0
pn_w, pn_d = 42.0, 40.0         # PN532; pn_d runs towards the centre. Swap the
                                # two if the pin header is on a longer edge.
pcb_t = 1.6
jumper_h = 24.0                 # pin header + plugged jumper + wire bend

# Load cell
cell_l, cell_w = 75.0, 13.0
cell_hole_range = (3.5, 17.5)   # screw centres may be this far from the cell's end
cell_screw_slot = 4.6           # clears M4
cell_head_slot = 10.0           # clears an M4 washer (9 mm)
cell_grip = 5.0                 # plastic under the screw head -> M4 x 12
cell_pad = 20.0                 # contact length at each end (the glue starts at ~26)
glue_clr = 3.0                  # room for the glue over the strain gauges

# Housing
inner_r = 80.0
wall = 2.4
floor_t = 3.0
deck_z = 35.0                   # inner height, set by the jumpers on the ESP32
deck_t = 2.4
fit = 0.4                       # clearance between printed parts, and around boards

# Platform
gap = 2.0                       # platform to deck
plate_t = 6.0                   # stiff enough for a spool put down off-centre
spine_w = 15.0                  # stiffening beam under the platform, over the cell
hub_d = 52.0                    # Bambu spools have a hole of about 55
hub_h = 8.0
hub_spigot_d = 24.0
hub_spigot_h = 3.0
mark_depth = 0.6                # NFC symbol: 3 layers of 0.2

# Reader
pn_y = 51.0                     # centre of the PN532; its coil covers a tag at 56
pn_skin = 1.2                   # deck thickness in front of the reader
pn_ledge = 1.5                  # room for the solder joints on the antenna side
pn_lip = 0.9                    # how far the rails reach over the board's edge
pn_slack = 0.5                  # vertical play, needed to tilt the board in

# Feet (TPU)
foot_r = 72.0                   # distance from the centre, as far out as they fit
foot_d = 18.0
foot_h = 2.5                    # height below the base
foot_plug_d = 12.0              # pocket diameter
foot_plug_h = 3.6
foot_press = 0.2                # the plug is this much larger than its pocket
foot_pocket_h = 4.0
foot_roof = 2.0                 # base material above the pocket

# Screws
m3_pilot = 2.6                  # M3 cuts its own thread in the plastic
m3_clear = 3.4
lid_hole = m3_pilot             # e.g. 4.0 to put in heat-set inserts more easily
esp_post_r = 2.5
esp_pilot = 1.7                 # M2 cuts its own thread in the plastic

# Positions
esp_boss_h = 6.0                # room for the USB socket and the ESP32 module
hx_boss_h = 5.0                 # room for the solder joints
hx_wall = 1.6
hx_grip = 1.5                   # height of the holder above the board
rib_t = 2.5                     # ribs that stiffen the floor around the load cell
rib_x = -25.3                   # cross rib, between the ESP32 and the HX711
esp_y = -(inner_r - 2.0) + esp_l / 2    # USB socket right behind the wall
hx_x, hx_y = -45.0, -32.0               # long side along y
post_angles = (30, 150, 210, 330)
post_r = inner_r - 4.5
post_d = 8.0
usb_w, usb_h = 15.0, 9.5                # opening for the plug's housing

# --- 2. DERIVED ---
outer_r = inner_r + wall
cell_z = deck_z - 5.0 - cell_w          # underside of the load cell
cell_top = cell_z + cell_w
deck_top = deck_z + deck_t
plate_z = deck_top + gap
plate_top = plate_z + plate_t
spine_z = cell_top + glue_clr
spine_x = cell_l / 2 + 4.0
end = cell_l / 2
hole_mid = end - sum(cell_hole_range) / 2
hole_span = cell_hole_range[1] - cell_hole_range[0]
stop_x = end - 10.0                     # between the free end's two holes
esp_z = floor_t + esp_boss_h
hx_z = floor_t + hx_boss_h
posts = [(post_r * cos(radians(a)), post_r * sin(radians(a))) for a in post_angles]
esp_posts = [
    (sx * esp_hole_w / 2, esp_y + sy * esp_hole_l / 2) for sx in (-1, 1) for sy in (-1, 1)
]
feet_at = [(foot_r * cos(radians(a)), foot_r * sin(radians(a))) for a in range(0, 360, 60)]

UP = (Align.CENTER, Align.CENTER, Align.MIN)


def cyl(x, y, z0, z1, r):
    return Pos(x, y, z0) * Cylinder(r, z1 - z0, align=UP)


def box(x0, x1, y0, y1, z0, z1):
    return Pos((x0 + x1) / 2, (y0 + y1) / 2, z0) * Box(x1 - x0, y1 - y0, z1 - z0, align=UP)


def slot(x, z0, z1, width):
    """Long hole along x that covers every allowed screw position."""
    return Pos(x, 0, z0) * extrude(SlotCenterToCenter(hole_span, width), z1 - z0)


# --- 3. BASE ---
base = cyl(0, 0, 0, deck_z, outer_r)
base = chamfer(base.edges().group_by(Axis.Z)[0], 1.0)
base -= cyl(0, 0, floor_t, deck_z, inner_r)

# Pedestal for the load cell's wire end. Its lower part is longer to make room for
# the screw heads; only the pad on top touches the cell.
base += box(-end - 4.5, -end + 25.5, -8.25, 8.25, 0, cell_z - glue_clr)
base += box(-end - 2.5, -end + cell_pad, -8.25, 8.25, 0, cell_z)
base -= slot(-hole_mid, 0, cell_z - cell_grip, cell_head_slot)
base -= slot(-hole_mid, 0, cell_z, cell_screw_slot)

# Overload stop: an M3 x 12 screw from below, set just short of the free end
base += cyl(stop_x, 0, 0, cell_z - glue_clr, 6.5)
base -= cyl(stop_x, 0, 0, 6.0, 3.3)
base -= cyl(stop_x, 0, 0, cell_z, m3_pilot / 2)

# Lid posts, trimmed to the housing
for x, y in posts:
    base += cyl(x, y, 0, deck_z, post_d / 2) & cyl(0, 0, 0, deck_z, inner_r + 0.5)
    base -= cyl(x, y, deck_z - 12, deck_z, lid_hole / 2)

# Ribs: they keep the pedestal from tilting under load. Two run along the cell and
# one across, from wall to wall, all below the space the cell needs to bend.
rib_h = cell_z - glue_clr
ribs = box(-outer_r, outer_r, -8.25, 8.25, 0, rib_h) - box(-outer_r, outer_r, rib_t - 8.25, 8.25 - rib_t, 0, rib_h)
for y0, y1 in ((-outer_r, -8.25), (8.25, outer_r)):
    ribs += box(rib_x - rib_t / 2, rib_x + rib_t / 2, y0, y1, 0, rib_h)
base += ribs & cyl(0, 0, 0, deck_z, inner_r + 0.5)

# ESP32 posts
for x, y in esp_posts:
    base += cyl(x, y, 0, esp_z, esp_post_r) & cyl(0, 0, 0, deck_z, inner_r + 0.5)
    base -= cyl(x, y, 1.2, esp_z, esp_pilot / 2)

# HX711 holder: the board lies on two ledges along its long sides, between four
# corners. The ends stay open for the wires.
hx_x1, hx_y1 = hx_w / 2 + fit, hx_l / 2 + fit
hx_top = hx_z + pcb_t + hx_grip
holder = box(-hx_x1 - hx_wall, hx_x1 + hx_wall, -hx_y1 - hx_wall, hx_y1 + hx_wall, 0, hx_top)
holder -= box(-hx_x1, hx_x1, -hx_y1, hx_y1, hx_z, hx_top)
holder -= box(-hx_x1 + 1.5, hx_x1 - 1.5, -hx_y1 - hx_wall, hx_y1 + hx_wall, 0, hx_top)
base += Pos(hx_x, hx_y, 0) * holder

# USB opening and vents beside it (they also let the board's LED shine out)
usb_mid = esp_z - 1.6                   # middle of the USB socket
usb_z0 = max(floor_t, usb_mid - usb_h / 2)
base -= box(-usb_w / 2, usb_w / 2, -outer_r - 1, -inner_r + 2, usb_z0, usb_z0 + usb_h)
for a in (-26, -21, -16, 16, 21, 26):
    base -= Rot(0, 0, a) * box(-1, 1, -outer_r - 1, -inner_r + 1, floor_t + 1, floor_t + 15)

# Pockets for the feet, thickened on the inside
for x, y in feet_at:
    pocket_top = foot_pocket_h + foot_roof
    base += cyl(x, y, 0, pocket_top, foot_plug_d / 2 + wall) & cyl(0, 0, 0, deck_z, inner_r + 0.5)
    base -= cyl(x, y, 0, foot_pocket_h, foot_plug_d / 2)

# --- 4. DECK ---
deck = cyl(0, 0, deck_z, deck_top, outer_r)
lip = cyl(0, 0, deck_z - 3, deck_z, inner_r - fit) - cyl(0, 0, deck_z - 3, deck_z, inner_r - fit - 1.6)
for x, y in posts:
    lip -= cyl(x, y, deck_z - 3, deck_z, post_d / 2 + fit)
deck += lip
deck = chamfer(deck.edges().filter_by(GeomType.CIRCLE).group_by(Axis.Z)[-1], 0.6)
deck -= box(-spine_x - 2, spine_x + 2, -spine_w / 2 - 2, spine_w / 2 + 2, deck_z, deck_top)
for x, y in posts:                      # countersunk M3
    deck -= cyl(x, y, deck_z, deck_top, m3_clear / 2)
    deck -= Pos(x, y, deck_top - 1.6) * Cone(m3_clear / 2, 3.3, 1.6, align=UP)

# PN532 pocket. The board lies with its antenna side up, slides in from the
# centre and snaps behind a low ridge.
pw, pd = pn_w / 2 + fit, pn_d / 2 + fit
skin_z = deck_top - pn_skin
pn_top = skin_z - pn_ledge              # antenna side of the board
lip_top = pn_top - pcb_t - pn_slack
lip_z = lip_top - 1.2
y_in, y_out = pn_y - pd, pn_y + pd
deck -= box(-pw, pw, y_in, y_out, deck_z, skin_z)
for s in (-1, 1):
    rail = box(pw, pw + 1.6, y_in - 1.5, y_out + 1.6, lip_z, deck_z)
    rail += box(pw - pn_lip - fit, pw, y_out - 26, y_out, lip_z, lip_top)
    rail += box(pw - 2.0, pw, y_in, y_out, pn_top, skin_z)
    deck += rail if s > 0 else mirror(rail, Plane.YZ)
deck += box(-pw, pw, y_out, y_out + 1.6, lip_z, deck_z)
deck += box(-6, 6, y_in - 1.5, y_in, pn_top - 0.8, deck_z)

# --- 5. PLATFORM ---
plate = cyl(0, 0, plate_z, plate_top, outer_r)
plate = chamfer(plate.edges().filter_by(GeomType.CIRCLE), 0.8)
plate += box(-spine_x, spine_x, -spine_w / 2, spine_w / 2, spine_z, plate_z)
plate += box(end - cell_pad, spine_x, -spine_w / 2, spine_w / 2, cell_top, spine_z)
plate -= slot(hole_mid, cell_top + cell_grip, plate_top, cell_head_slot)
plate -= slot(hole_mid, cell_top, plate_top, cell_screw_slot)
plate -= cyl(0, 0, plate_top - hub_spigot_h, plate_top, hub_spigot_d / 2)

# NFC symbol above the reader, seen from the side opposite the USB cable. It is
# engraved; the inlay fills it flush when printing with a second colour.
mark = RectangleRounded(38, 38, 6) - RectangleRounded(35, 35, 4.5)
for r in (5.5, 10.5, 15.5, 20.5):
    mark += SlotArc(CenterArc((-12.4, 0), r, -40, 80), 2.0)
inlay = Pos(0, pn_y, plate_top - mark_depth) * Rot(0, 0, 180) * extrude(mark, mark_depth)
# The deck also fits turned by 180 degrees, with the reader above the ESP32, for short
# wires. The platform doesn't, so it has a second version with the symbol on that side.
inlay_turned = Rot(0, 0, 180) * inlay
plate_turned = plate - inlay_turned
plate -= inlay

# --- 6. HUB ---
hub = cyl(0, 0, plate_top, plate_top + hub_h, hub_d / 2)
hub = chamfer(hub.edges().group_by(Axis.Z)[-1], 3.0)
hub += cyl(0, 0, plate_top - hub_spigot_h + 0.3, plate_top, hub_spigot_d / 2 - 0.1)

# --- 7. FEET ---
foot = cyl(0, 0, -foot_h, 0, foot_d / 2)
foot = chamfer(foot.edges().group_by(Axis.Z)[0], 0.5)
plug = cyl(0, 0, 0, foot_plug_h, (foot_plug_d + foot_press) / 2)
foot += chamfer(plug.edges().group_by(Axis.Z)[-1], 0.8)
foot -= cyl(0, 0, -foot_h, foot_plug_h, 1.0)    # lets the air out when pressing it in
feet = Compound(children=[Pos(x, y, 0) * copy(foot) for x, y in feet_at])
feet_layout = Compound(children=[loc * copy(foot) for loc in GridLocations(24, 24, 3, 2)])

# --- 8. ELECTRONICS (simplified, for the assembly only) ---
cell = box(-end, end, -cell_w / 2, cell_w / 2, cell_z, cell_top)
for x in (-4, 4):
    cell -= Pos(x, 0, cell_z + cell_w / 2) * Rot(90, 0, 0) * Cylinder(5.8, cell_w)
esp = box(-esp_w / 2, esp_w / 2, esp_y - esp_l / 2, esp_y + esp_l / 2, esp_z, esp_z + pcb_t)
esp += box(-4, 4, esp_y - esp_l / 2 - 1, esp_y - esp_l / 2 + 5, esp_z - 3.2, esp_z)
esp += box(-9, 9, esp_y + esp_l / 2 - 26, esp_y + esp_l / 2, esp_z - 3.2, esp_z)
hx = box(hx_x - hx_w / 2, hx_x + hx_w / 2, hx_y - hx_l / 2, hx_y + hx_l / 2, hx_z, hx_z + pcb_t)
pn = box(-pn_w / 2, pn_w / 2, pn_y - pn_d / 2, pn_y + pn_d / 2, pn_top - pcb_t, pn_top)

parts = {"Base": base, "Deck": deck, "Platform": plate, "Hub": hub, "Feet": feet}
boards = {"Load cell": cell, "ESP32": esp, "HX711": hx, "PN532": pn}
colors = {
    "Base": "slategray", "Deck": "lightsteelblue", "Platform": "whitesmoke", "Hub": "orange", "Feet": "dimgray",
    "Load cell": "silver", "ESP32": "black", "HX711": "green", "PN532": "red",
}
inlay.label, inlay.color = "NFC symbol", Color("orange")
for name, shape in (parts | boards).items():
    shape.label = name
    shape.color = Color(colors[name])

# --- 9. EXPORT ---
if __name__ == "__main__":
    models = Path(__file__).resolve().parent.parent / "models"
    models.mkdir(exist_ok=True)
    exports = parts | {"Feet": feet_layout, "Platform_Reader_Above_ESP32": plate_turned}
    inlays = {"Platform": inlay, "Platform_Reader_Above_ESP32": inlay_turned}
    for name, shape in exports.items():
        # Base and feet stand on their underside, the other parts on their upper face
        turn = Rot(0, 0, 0) if name in ("Base", "Feet") else Rot(180, 0, 0)
        turn = Pos(0, 0, -(turn * shape).bounding_box().min.Z) * turn
        turned = turn * shape
        stem = str(models / f"SpoolBuddy_Lite_{name}")
        export_step(turned, stem + ".step")
        export_stl(turned, stem + ".stl", tolerance=0.05, angular_tolerance=0.2)
        mesh = Mesher()
        mesh.add_shape(turned.solids(), linear_deflection=0.05, angular_deflection=0.2)
        mesh.write(stem + ".3mf")
        if name in inlays:  # slicers load a STEP file as one object with several parts
            turned_inlay = turn * inlays[name]
            turned_inlay.label, turned_inlay.color = inlay.label, inlay.color
            both = Compound(label="Platform with NFC symbol", children=[copy(turned), turned_inlay])
            export_step(both, stem + "_2_Colours.step")
        size = turned.bounding_box().size
        print(f"{name}: {size.X:.1f} x {size.Y:.1f} x {size.Z:.1f} mm, {turned.volume / 1000:.0f} cm3")
    assembly = Compound(label="SpoolBuddy lite", children=[*parts.values(), inlay, *boards.values()])
    export_step(assembly, str(models / "SpoolBuddy_Lite_Assembly.step"))
    print(f"Reader to spool: {plate_top - pn_top:.1f} mm")

    try:
        from ocp_vscode import show
        show(*parts.values(), inlay, *boards.values(), names=[*parts, "NFC symbol", *boards])
    except Exception:  # no viewer running (e.g. headless)
        pass
