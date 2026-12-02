"""
CanSat - Fusion 360 script.  Builds the whole CanSat from cansat_layout.py:
printed structure (caps, shell, decks, columns, clips, ballast boxes), every
electronics module as a named block, and the parachute / antenna above the can.

Run it:  Fusion 360 -> Utilities -> ADD-INS -> Scripts and Add-Ins -> Scripts tab
         -> green "+" -> pick this "cansat" folder -> select "cansat_fusion" -> Run.
         Start from a NEW empty design (it builds into the active design).

Change dimensions in cansat_layout.py, open a new design and run again.
Fusion works internally in cm; the layout file is in mm (converted below).
"""
import adsk.core, adsk.fusion, traceback, os, sys, math, importlib

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import cansat_layout as L
importlib.reload(L)                     # pick up edits without restarting Fusion

app = adsk.core.Application.get()
ui = app.userInterface
MM = 0.1                                # mm -> cm


def P(x, y, z=0.0):
    return adsk.core.Point3D.create(x * MM, y * MM, z * MM)


def V(mm):
    return adsk.core.ValueInput.createByReal(mm * MM)


# ---------------------------------------------------------------- appearances
COLOR_RGB = {"orange": (240, 140, 40), "white": (230, 230, 232), "grey": (150, 150, 155),
             "dark": (55, 55, 60), "silver": (195, 200, 210), "black": (25, 25, 25),
             "blue": (40, 110, 220), "red": (200, 50, 50), "green": (40, 160, 80),
             "purple": (140, 70, 200), "gold": (220, 180, 40), "parachute": (255, 90, 60)}
_app_cache = {}


def appearance(design, color):
    """A plain coloured appearance per colour name; silently skipped if the library isn't there."""
    if color in _app_cache:
        return _app_cache[color]
    result = None
    try:
        lib = None
        for name in ("Fusion Appearance Library", "Fusion 360 Appearance Library"):
            lib = app.materialLibraries.itemByName(name)
            if lib:
                break
        base = None
        if lib:
            for key in ("Plastic - Matte (Yellow)", "Plastic - Glossy (Yellow)"):
                base = lib.appearances.itemByName(key)
                if base:
                    break
            if not base:
                for k in range(lib.appearances.count):
                    a = lib.appearances.item(k)
                    if a.name.startswith("Plastic"):
                        base = a
                        break
        if base:
            new = design.appearances.itemByName("CanSat " + color) or design.appearances.addByCopy(base, "CanSat " + color)
            r, g, b = COLOR_RGB.get(color, (200, 200, 200))
            for k in range(new.appearanceProperties.count):
                prop = new.appearanceProperties.item(k)
                if prop.objectType == adsk.core.ColorProperty.classType() and prop.id in ("opaque_albedo", "generic_diffuse", "metal_f0"):
                    adsk.core.ColorProperty.cast(prop).value = adsk.core.Color.create(r, g, b, 255)
            result = new
    except Exception:
        result = None
    _app_cache[color] = result
    return result


# ---------------------------------------------------------------- helpers
def new_component(parent, name):
    occ = parent.occurrences.addNewComponent(adsk.core.Matrix3D.create())
    occ.component.name = name
    return occ.component


def plane_at(comp, z_mm):
    """Construction plane parallel to XY at height z (hidden)."""
    if abs(z_mm) < 1e-9:
        return comp.xYConstructionPlane
    pin = comp.constructionPlanes.createInput()
    pin.setByOffset(comp.xYConstructionPlane, V(z_mm))
    pl = comp.constructionPlanes.add(pin)
    pl.isLightBulbOn = False
    return pl


def sketch_at(comp, z_mm):
    sk = comp.sketches.add(plane_at(comp, z_mm))
    sk.isVisible = False
    return sk


def largest_profile(sk):
    best, area = None, -1
    for k in range(sk.profiles.count):
        pr = sk.profiles.item(k)
        a = pr.areaProperties().area
        if a > area:
            best, area = pr, a
    return best


def ring_profile(sk):
    for k in range(sk.profiles.count):
        pr = sk.profiles.item(k)
        if pr.profileLoops.count == 2:
            return pr
    return largest_profile(sk)


def extrude(comp, profile, h_mm, op=adsk.fusion.FeatureOperations.NewBodyFeatureOperation):
    return comp.features.extrudeFeatures.addSimple(profile, V(h_mm), op)


def name_body(ext, name, design, color):
    if ext and ext.bodies.count:
        b = ext.bodies.item(0)
        b.name = name
        ap = appearance(design, color)
        if ap:
            try:
                b.appearance = ap
            except Exception:
                pass
        return b
    return None


def circle(sk, x, y, r_mm):
    sk.sketchCurves.sketchCircles.addByCenterRadius(P(x, y), r_mm * MM)


def rect(sk, x0, y0, x1, y1):
    sk.sketchCurves.sketchLines.addTwoPointRectangle(P(x0, y0), P(x1, y1))


# ---------------------------------------------------------------- builders per kind
def build_item(design, comp, it):
    x, y, z = it["pos"]
    kind = it["kind"]
    color = it.get("color", "grey")
    if kind == "cyl":
        sk = sketch_at(comp, z)
        circle(sk, x, y, it["d"] / 2)
        return name_body(extrude(comp, largest_profile(sk), it["h"]), it["name"], design, color)

    if kind == "tube":
        sk = sketch_at(comp, z)
        circle(sk, x, y, it["od"] / 2)
        circle(sk, x, y, it["id"] / 2)
        return name_body(extrude(comp, ring_profile(sk), it["h"]), it["name"], design, color)

    if kind == "disc":
        sk = sketch_at(comp, z)
        circle(sk, x, y, it["d"] / 2)
        for hx, hy, hd in it.get("holes", []):
            circle(sk, hx, hy, hd / 2)
        for sx, sy, sw, sl in it.get("slots", []):
            rect(sk, sx - sw / 2, sy - sl / 2, sx + sw / 2, sy + sl / 2)
        return name_body(extrude(comp, largest_profile(sk), it["t"]), it["name"], design, color)

    if kind == "box":
        w, l = it["w"], it["l"]
        sk = sketch_at(comp, z)
        rect(sk, x - w / 2, y - l / 2, x + w / 2, y + l / 2)
        cut = it.get("cutout")
        if cut:                                   # open-top pocket (clip / ballast box)
            cw, cl = cut
            rect(sk, x - cw / 2, y - cl / 2, x + cw / 2, y + cl / 2)
        body = name_body(extrude(comp, largest_profile(sk), it["h"]), it["name"], design, color)
        if cut and body:                          # give the pocket a 1.5 mm floor
            sk2 = sketch_at(comp, z)
            rect(sk2, x - w / 2, y - l / 2, x + w / 2, y + l / 2)
            extrude(comp, largest_profile(sk2), 1.5, adsk.fusion.FeatureOperations.JoinFeatureOperation)
        return body
    raise ValueError("unknown kind " + kind)


def cut_shell_windows(comp, shell_body):
    """Radial windows through the shell (USB-C port, barometer vents).
    Each window is a small block (rotated to face outward) that is subtracted with Combine."""
    r_in, r_out = L.CAN_D / 2 - L.WALL - 1.0, L.CAN_D / 2 + 1.0
    for name, ang, zc, w, h in L.SHELL_CUTS:
        a = math.radians(ang)
        ux, uy = math.cos(a), math.sin(a)          # outward
        tx, ty = -uy, ux                           # tangent
        corners = [(r_in, -w / 2), (r_out, -w / 2), (r_out, w / 2), (r_in, w / 2)]
        pts = [P(ux * r + tx * t, uy * r + ty * t) for r, t in corners]
        sk = sketch_at(comp, zc - h / 2)
        lines = sk.sketchCurves.sketchLines
        for k in range(4):
            lines.addByTwoPoints(pts[k], pts[(k + 1) % 4])
        tool = extrude(comp, largest_profile(sk), h).bodies.item(0)
        tools = adsk.core.ObjectCollection.create()
        tools.add(tool)
        cin = comp.features.combineFeatures.createInput(shell_body, tools)
        cin.operation = adsk.fusion.FeatureOperations.CutFeatureOperation
        cin.isKeepToolBodies = False
        comp.features.combineFeatures.add(cin)


# ---------------------------------------------------------------- main
def run(context):
    try:
        design = adsk.fusion.Design.cast(app.activeProduct)
        if not design:
            ui.messageBox("Open a Fusion design first (File > New Design), then run the script again.")
            return
        design.designType = adsk.fusion.DesignTypes.ParametricDesignType
        root = design.rootComponent

        top = new_component(root, "CanSat")
        groups = [("Structure (3D printed)", L.STRUCTURE),
                  ("Electronics", L.ELECTRONICS),
                  ("Recovery & antenna (above can)", L.ABOVE)]
        shell_body = None
        built, failed = 0, []
        for gname, items in groups:
            gcomp = new_component(top, gname)
            for it in items:
                try:
                    comp = new_component(gcomp, it["name"])
                    body = build_item(design, comp, it)
                    if it["name"] == "Shell":
                        shell_body, shell_comp = body, comp
                    built += 1
                except Exception:
                    failed.append(it["name"])
        if shell_body:
            try:
                cut_shell_windows(shell_comp, shell_body)
            except Exception:
                failed.append("shell windows: " + traceback.format_exc().splitlines()[-1])

        app.activeViewport.fit()
        msg = (f"CanSat built: {built} parts.\n"
               f"Estimated flight mass: {L.mass_budget():.0f} g (ESA window 300-350 g).\n"
               f"Envelope: {L.CAN_D:.0f} mm dia x {L.CAN_H:.0f} mm + {L.TOP_ALLOW:.0f} mm above for the parachute.\n\n"
               "Tip: hide 'Shell' to see inside. Export printed parts from 'Structure (3D printed)' as STL.")
        if failed:
            msg += "\n\nCould not build: " + ", ".join(failed)
        ui.messageBox(msg, "CanSat")
    except Exception:
        ui.messageBox("CanSat script failed:\n" + traceback.format_exc())
