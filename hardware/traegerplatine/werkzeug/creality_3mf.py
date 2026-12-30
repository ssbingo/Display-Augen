# Übernommen aus einem eigenen früheren Projekt (Druckprojekte für Creality Print 7) und auf
# Creality Print V8 umgestellt; hier unter der Lizenz dieses Repositorys.
"""
Schreibt ein Druckprojekt (3MF) für Creality Print V8 (8.0.0.7721) mit Creality K2 Plus, Düse 0,4 mm, und Hyper PETG-CF.

Die Einstellungen stammen aus den Systemprofilen von Creality Print (Quellcode, Stand v8.0.0):
  Drucker  "Creality K2 Plus 0.4 nozzle"
  Prozess  "0.20mm Standard @Creality K2 Plus 0.4 nozzle"
  Filament "Hyper PETG-CF @Creality K2 Plus 0.4 nozzle"
Jedes Profil wird samt Vererbung aufgelöst. Als Gerüst dient eine Projektdatei aus den Tests von Creality Print
(tests/engine_test/develop-case-packs/inputs/support-normal.3mf, K2 mit 4 Filamenten), damit alle Einträge vorhanden sind, die
Creality Print selbst schreibt; ohne sie ergänzt Creality Print fehlende Werte mit allgemeinen Vorgaben statt mit
dem Druckerprofil (bbs_3mf.cpp, Laden der Projekteinstellungen).

Abweichungen vom Prozessprofil stehen als Einstellungen am Objekt (bleiben beim Wechsel des Prozessprofils
erhalten), Abweichungen vom Filamentprofil in den Projekteinstellungen (Filament erscheint dann als geändert).
Die Profile werden einmal von GitHub geladen und in ~/.cache/display-augen/crealityprint-v8.0.0 abgelegt.
"""
import io
import json
import pathlib
import urllib.parse
import urllib.request
import zipfile

TAG = "v8.0.0"
RAW = f"https://raw.githubusercontent.com/CrealityOfficial/CrealityPrint/{TAG}/"
CACHE = pathlib.Path.home() / ".cache" / "display-augen" / f"crealityprint-{TAG}"
PROFILES = "resources/profiles/Creality/"
TEMPLATE = "tests/engine_test/develop-case-packs/inputs/support-normal.3mf"

PRINTER = "Creality K2 Plus 0.4 nozzle"
PROCESS = "0.20mm Standard @Creality K2 Plus 0.4 nozzle"
FILAMENT = "Hyper PETG-CF @Creality K2 Plus 0.4 nozzle"
APP_VERSION = "8.0.0.7721"

# Einträge der Profile, die nicht in die Projekteinstellungen gehören
META = {"type", "name", "inherits", "from", "instantiation", "setting_id", "filament_id", "compatible_printers",
        "compatible_printers_condition", "compatible_prints", "compatible_prints_condition", "bed_type",
        "wall_infill_order", "adaptive_layer_height", "description"}


def _fetch(path):
    f = CACHE / path
    if not f.exists():
        f.parent.mkdir(parents=True, exist_ok=True)
        with urllib.request.urlopen(RAW + urllib.parse.quote(path), timeout=60) as r:
            f.write_bytes(r.read())
    return f


def _profile(kind, name):
    """Profil samt Vererbung, das Kind überschreibt die Eltern."""
    chain = []
    while name:
        j = json.loads(_fetch(f"{PROFILES}{kind}/{name}.json").read_text(encoding="utf-8"))
        chain.append(j)
        name = j.get("inherits")
    out = {}
    for j in reversed(chain):
        out.update(j)
    return out, chain[0]


def project_settings(filament_overrides):
    """Vollständige Projekteinstellungen für 1 Filament."""
    with zipfile.ZipFile(_fetch(TEMPLATE)) as z:
        cfg = json.loads(z.read("Metadata/project_settings.config"))
    n_tpl = len(cfg["filament_settings_id"])
    machine, _ = _profile("machine", PRINTER)
    process, _ = _profile("process", PROCESS)
    filament, fil_own = _profile("filament", FILAMENT)
    fil_keys = {k for k, v in cfg.items() if isinstance(v, list) and len(v) == n_tpl} - set(machine)

    # Werte, die nur die Profile des Gerüsts (K2) setzen, gehören nicht zum K2 Plus: entfernen, dann nimmt
    # Creality Print dafür seine Vorgaben wie beim Profil des K2 Plus
    ours = set(machine) | set(process) | set(filament)
    for kind, tpl_name in (("machine", cfg["printer_settings_id"]), ("process", cfg["print_settings_id"]),
                           ("filament", cfg["filament_settings_id"][0])):
        for k in _profile(kind, tpl_name)[0]:
            if k not in ours and k not in META:
                cfg.pop(k, None)
                fil_keys.discard(k)

    # Gerüst auf 1 Filament kürzen (Einträge je Filament; Matrizen n × n; je Filament 2 Werte)
    for k in fil_keys:
        cfg[k] = cfg[k][:1]
    cfg["flush_volumes_matrix"] = ["0"]
    cfg["transmittance_matrix"] = cfg["transmittance_matrix"][:1]
    cfg["flush_volumes_vector"] = cfg["flush_volumes_vector"][:2]

    for src, per_filament in ((machine, False), (process, False), (filament, True)):
        for k, v in src.items():
            if k in META:
                continue
            if per_filament and not isinstance(v, list):
                v = [v]
            elif not per_filament and isinstance(cfg.get(k), list) and not isinstance(v, list):
                v = v.split(",")             # Profile schreiben Listen kommagetrennt, das Projekt als Liste
            cfg[k] = v
    cfg["filament_ids"] = [fil_own.get("filament_id", filament.get("filament_id", ""))]
    cfg["filament_colour"] = ["#000000"]
    cfg["default_filament_colour"] = [""]
    for k, v in filament_overrides.items():
        cfg[k] = [v]

    cfg["print_settings_id"] = PROCESS
    cfg["filament_settings_id"] = [FILAMENT]
    cfg["printer_settings_id"] = PRINTER
    cfg["curr_bed_type"] = "Textured PEI Plate"
    cfg["different_settings_to_system"] = ["", ";".join(sorted(filament_overrides)), ""]
    cfg["version"] = APP_VERSION
    cfg["from"] = "project"
    cfg["name"] = "project_settings"
    return cfg


def _xml_attr(s):
    return s.replace("&", "&amp;").replace('"', "&quot;").replace("<", "&lt;").replace(">", "&gt;")


def write(path, volumes, name, object_settings, filament_overrides, bed=(350.0, 350.0)):
    """Schreibt das Projekt. volumes: Liste (vertices, faces, Name, Typ) in mm, Unterseite bei z = 0; das erste ist
    das Teil selbst ("normal_part"), weitere zum Beispiel "support_blocker". Alle werden gemeinsam um die Mitte des
    ersten gelegt, damit sie zueinander stimmen."""
    import numpy as np
    v0 = np.asarray(volumes[0][0], dtype=float)
    lo, hi = v0.min(0), v0.max(0)
    c = (lo + hi) / 2                            # Netz um seine Mitte, wie Creality Print es ablegt
    half_h = (hi[2] - lo[2]) / 2

    obj = io.StringIO()
    obj.write('<?xml version="1.0" encoding="UTF-8"?>\n<model unit="millimeter" xml:lang="en-US" '
              'xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02" '
              'xmlns:BambuStudio="http://schemas.bambulab.com/package/2021" '
              'xmlns:p="http://schemas.microsoft.com/3dmanufacturing/production/2015/06" requiredextensions="p">\n'
              ' <metadata name="BambuStudio:3mfVersion">1</metadata>\n <resources>\n')
    for i, (verts, faces, _, _) in enumerate(volumes, start=1):
        v = np.asarray(verts, dtype=float) - c
        obj.write(f'  <object id="{i}" p:UUID="000{i}0000-81cb-4c03-9d28-80fed5dfa1dc" type="model">\n   <mesh>\n    <vertices>\n')
        for x, y, z in v:
            obj.write(f'     <vertex x="{x:.6g}" y="{y:.6g}" z="{z:.6g}"/>\n')
        obj.write('    </vertices>\n    <triangles>\n')
        for a, b, d in faces:
            obj.write(f'     <triangle v1="{a}" v2="{b}" v3="{d}"/>\n')
        obj.write('    </triangles>\n   </mesh>\n  </object>\n')
    obj.write(' </resources>\n <build/>\n</model>\n')
    main_id = len(volumes) + 1
    components = "".join(
        f'    <component p:path="/3D/Objects/object_1.model" objectid="{i}" p:UUID="000{i}0000-b206-40ff-9872-83e8017abed1" '
        f'transform="1 0 0 0 1 0 0 0 1 0 0 0"/>\n' for i in range(1, len(volumes) + 1))
    parts = "".join(f'''    <part id="{i}" subtype="{typ}">
      <metadata key="name" value="{_xml_attr(vname)}"/>
      <metadata key="matrix" value="1 0 0 0 0 1 0 0 0 0 1 0 0 0 0 1"/>
      <metadata key="extruder" value="1"/>
      <mesh_stat edges_fixed="0" degenerate_facets="0" facets_removed="0" facets_reversed="0" backwards_edges="0"/>
    </part>
''' for i, (_, _, vname, typ) in enumerate(volumes, start=1))

    tx, ty = bed[0] / 2, bed[1] / 2
    main = f'''<?xml version="1.0" encoding="UTF-8"?>
<model unit="millimeter" xml:lang="en-US" xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02" xmlns:BambuStudio="http://schemas.bambulab.com/package/2021" xmlns:p="http://schemas.microsoft.com/3dmanufacturing/production/2015/06" requiredextensions="p">
 <metadata name="Application">Creality_Print V{APP_VERSION}</metadata>
 <metadata name="BambuStudio:3mfVersion">1</metadata>
 <metadata name="Copyright">Display-Augen, PolyForm Noncommercial 1.0.0</metadata>
 <metadata name="Title">{_xml_attr(name)}</metadata>
 <resources>
  <object id="{main_id}" p:UUID="0000000{main_id}-61cb-4c03-9d28-80fed5dfa1dc" type="model">
   <components>
{components}   </components>
  </object>
 </resources>
 <build p:UUID="2c7c17d8-22b5-4d84-8835-1976022ea369">
  <item objectid="{main_id}" p:UUID="0000000{main_id}-b1ec-4553-aec9-835e5b724bb4" transform="1 0 0 0 1 0 0 0 1 {tx:g} {ty:g} {half_h:.6g}" printable="1"/>
 </build>
</model>
'''
    meta = "".join(f'    <metadata key="{k}" value="{_xml_attr(str(val))}"/>\n' for k, val in object_settings.items())
    settings = f'''<?xml version="1.0" encoding="UTF-8"?>
<config>
  <object id="{main_id}">
    <metadata key="name" value="{_xml_attr(name)}"/>
    <metadata key="extruder" value="1"/>
{meta}{parts}  </object>
  <plate>
    <metadata key="plater_id" value="1"/>
    <metadata key="plater_name" value=""/>
    <metadata key="locked" value="false"/>
    <metadata key="curr_bed_type" value="Textured PEI Plate"/>
    <model_instance>
      <metadata key="object_id" value="{main_id}"/>
      <metadata key="instance_id" value="0"/>
      <metadata key="identify_id" value="1"/>
    </model_instance>
  </plate>
  <assemble>
   <assemble_item object_id="{main_id}" instance_id="0" transform="1 0 0 0 1 0 0 0 1 {tx:g} {ty:g} {half_h:.6g}" offset="0 0 0" />
  </assemble>
</config>
'''
    content_types = '''<?xml version="1.0" encoding="UTF-8"?>
<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">
 <Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>
 <Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/>
 <Default Extension="png" ContentType="image/png"/>
 <Default Extension="gcode" ContentType="text/x.gcode"/>
</Types>'''
    rels = '''<?xml version="1.0" encoding="UTF-8"?>
<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">
 <Relationship Target="/3D/3dmodel.model" Id="rel-1" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/>
</Relationships>'''
    model_rels = '''<?xml version="1.0" encoding="UTF-8"?>
<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">
 <Relationship Target="/3D/Objects/object_1.model" Id="rel-1" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/>
</Relationships>'''
    creality = f'''<?xml version="1.0" encoding="UTF-8"?>
<config>
    <metadata key="Company" value="Creality"/>
    <metadata key="Application" value="Creality_Print"/>
    <metadata key="AppVersion" value="{APP_VERSION}"/>
    <metadata key="AppStage" value="Release"/>
    <metadata key="FileVersion" value="1.0"/>
    <metadata key="FileType" value="Undefined"/>
</config>
'''
    cfg = project_settings(filament_overrides)
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("[Content_Types].xml", content_types)
        z.writestr("_rels/.rels", rels)
        z.writestr("3D/3dmodel.model", main)
        z.writestr("3D/_rels/3dmodel.model.rels", model_rels)
        z.writestr("3D/Objects/object_1.model", obj.getvalue())
        z.writestr("Metadata/model_settings.config", settings)
        z.writestr("Metadata/project_settings.config", json.dumps(cfg, indent=4, ensure_ascii=False))
        z.writestr("Metadata/creality.config", creality)
    return cfg
