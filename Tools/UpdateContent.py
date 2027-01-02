"""Makes the skill, attunement and weapon assets from the lists in Docs/Content/.

Run it in the Unreal Editor with:  Tools > Execute Python Script...
What it did is in the Output Log, on the lines that start with "Content:".

It reads Skills.json, Attunements.json and Weapons.json. An entry without an asset gets one,
and an asset that differs from its entry is changed to match it. So the lists
decide: a number changed only in the editor is put back.

It leaves alone:
- the picture, model and visuals of an asset that already has them, unless the
  entry names a picture in "image"
- entries with an "ownIdea", which need new code first, and equipment that
  gives a skill without an asset
- attunements without effects, which are not finished
- assets that are not in the lists. It never deletes anything.
- everything, while the game is playing in the editor. Stop it first.

Pictures come from Art/Icons/: the file in "image", or else T_Icon_<id>.png, if
there is one.
"""

import hashlib
import json
import os
import re

import unreal

ROOT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
ASSETS = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
SKILLS = "/Game/Skills/DA_Skill_"
ATTUNEMENTS = "/Game/Attunements/DA_Attunement_"
WEAPONS = "/Game/Weapons/DA_Weapon_"
ICONS = "/Game/UI/Icons"

# The game does not use the amount of these.
FIXED_STRENGTH = {"Fortify", "Vulnerability", "Poison", "Bleed", "Silence"}

# A new skill looks like this one, until it gets visuals of its own.
LOOKS_LIKE = {"FaithfulShield": "ShieldWall", "HealingTouch": "SecondWind", "Shockwave": "HeavyBlow",
              "GroundSlam": "Shockwave", "LightningBarrier": "ShieldWall"}

# The same for weapons.
WEAPON_LOOKS_LIKE = {"HuntingBow": "Longbow", "FarsightBow": "Longbow", "VenomBow": "Longbow"}

# The weapons that are part of a class's model. The others are in SM_Weapons.
CLASS_WEAPONS = {"Greatsword": "Warrior", "Mace": "Paladin", "Longbow": "Ranger", "Staff": "Wizard"}


def log(text):
    unreal.log("Content: " + text)


def read_list(name):
    with open(os.path.join(ROOT, "Docs", "Content", name + ".json"), encoding="utf-8-sig") as f:
        entries = [entry for entry in json.load(f)[name.lower()] if entry["id"]]
    ids = [entry["id"] for entry in entries]
    assert len(set(ids)) == len(ids), f"{name}.json has the same id twice"
    return entries


def choice(enum, name):
    """The value of an enum, e.g. "TempHealth" is UnitStat.TEMP_HEALTH in Python."""
    return getattr(enum, re.sub(r"(?<=[a-z])(?=[A-Z])", "_", name).upper())


def classes(entry):
    return [choice(unreal.UnitClass, name) for name in entry["classes"]]


def rarities():
    """The names of the equipment's rarities in the config file."""
    with open(os.path.join(ROOT, "Config", "DefaultGame.ini"), encoding="utf-8-sig") as f:
        return re.findall(r'^\+EquipmentRarities=\(Name="(\w+)"', f.read(), re.M)


def import_picture(source, path):
    """Makes or replaces a picture in the project."""
    folder, name = path.rsplit("/", 1)
    task = unreal.AssetImportTask()
    task.filename = source
    task.destination_path = folder
    task.destination_name = name
    task.replace_existing = True
    task.automated = True
    TOOLS.import_asset_tasks([task])
    icon = ASSETS.load_asset(path)
    if max(icon.blueprint_get_size_x(), icon.blueprint_get_size_y()) <= 64:
        # Pixel art: keeps the pixels sharp. A larger picture stays smooth.
        icon.set_editor_property("filter", unreal.TextureFilter.TF_NEAREST)
        icon.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    icon.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    icon.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    return icon


def find_icon(entry_id):
    """The picture, imported the first time. None if it is not drawn yet."""
    name = "T_Icon_" + entry_id
    path = f"{ICONS}/{name}"
    if ASSETS.does_asset_exist(path):
        return ASSETS.load_asset(path)
    source = os.path.join(ROOT, "Art", "Icons", name + ".png")
    if not os.path.exists(source):
        return None
    icon = import_picture(source, path)
    ASSETS.save_loaded_asset(icon)
    return icon


def chosen_icon(entry):
    """The picture that the entry names in "image". It is imported again when
    the file has changed. None if there is no such file."""
    source = os.path.join(ROOT, "Art", "Icons", entry["image"])
    if not os.path.isfile(source):
        unreal.log_error(f'Content: {entry["name"]}: there is no picture Art/Icons/{entry["image"]}')
        return None
    name = re.sub(r"\W", "_", os.path.splitext(entry["image"])[0])
    path = f"{ICONS}/{name if name.startswith('T_Icon_') else 'T_Icon_' + name}"
    with open(source, "rb") as f:
        version = hashlib.md5(f.read()).hexdigest()
    if ASSETS.does_asset_exist(path):
        icon = ASSETS.load_asset(path)
        if ASSETS.get_metadata_tag(icon, "ImageVersion") == version:
            return icon
    icon = import_picture(source, path)
    ASSETS.set_metadata_tag(icon, "ImageVersion", version)
    ASSETS.save_loaded_asset(icon)
    log("imported " + entry["image"])
    return icon


def add_icon(entry, values, first_values):
    """The list decides if it names a picture. Otherwise it is only filled in
    while the asset has none."""
    icon = chosen_icon(entry) if entry.get("image") else None
    if icon:
        values["icon"] = icon
    else:
        first_values["icon"] = find_icon(entry["id"])


def find_held_model(entry_id):
    """The model in the character's hand. None if there is none yet."""
    owner = CLASS_WEAPONS.get(entry_id)
    path = (f"/Game/Characters/SM_{owner}_Parts/StaticMeshes/SM_{owner}_Weapon" if owner
            else f"/Game/Characters/SM_Weapons/StaticMeshes/SM_Weapon_{entry_id}")
    return ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else None


def readable(value):
    """A value as text, to compare and to log it."""
    if isinstance(value, (list, unreal.Array)):
        return "[" + ", ".join(readable(item) for item in value) + "]"
    if isinstance(value, unreal.StructBase):
        return value.export_text()
    if isinstance(value, unreal.EnumBase):
        return value.name
    if isinstance(value, unreal.Object):
        return value.get_name()
    return str(value)


def stat_bonuses(effects):
    """Buffs or debuffs, as the game keeps them."""
    result = []
    for effect in effects:
        bonus = unreal.StatBonus()
        bonus.set_editor_property("stat", choice(unreal.UnitStat, effect["stat"]))
        bonus.set_editor_property("amount", effect.get("amount", 0))
        bonus.set_editor_property("turns", effect["turns"])
        bonus.set_editor_property("while_temp_health", effect.get("whileTempHealth", False))
        result.append(bonus)
    return result


def skill_bonuses(entry):
    """Buffs for every skill of a kind, as the game keeps them."""
    result = []
    for effect in entry["effects"]:
        if effect["type"] != "BuffPerSkill":
            continue
        assert effect["stat"] not in FIXED_STRENGTH, (
            f'{entry["name"]}: {effect["stat"]} has a fixed strength, so it cannot be a BuffPerSkill')
        bonus = unreal.SkillBonus()
        bonus.set_editor_property("bonus", stat_bonuses([effect])[0])
        bonus.set_editor_property("group", choice(unreal.SkillGroup, effect["count"]))
        bonus.set_editor_property("max_skills", effect.get("max", 0))
        result.append(bonus)
    return result


def attunement_bonuses(entry):
    """Buffs for every attunement of an element, as the game keeps them."""
    result = []
    for effect in entry["effects"]:
        if effect["type"] != "BuffPerAttunement":
            continue
        assert effect["stat"] not in FIXED_STRENGTH, (
            f'{entry["name"]}: {effect["stat"]} has a fixed strength, so it cannot be a BuffPerAttunement')
        bonus = unreal.AttunementBonus()
        bonus.set_editor_property("bonus", stat_bonuses([effect])[0])
        count = effect["count"]
        bonus.set_editor_property("element", choice(unreal.Element, "None" if count == "Any" else count))
        result.append(bonus)
    return result


def update(path, asset_class, values, first_values):
    """Makes the asset if needed, and changes what is different. first_values
    are only filled in while they are empty. True if it was saved."""
    made = not ASSETS.does_asset_exist(path)
    if made:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", asset_class)
        folder, name = path.rsplit("/", 1)
        asset = TOOLS.create_asset(name, folder, asset_class, factory)
    else:
        asset = ASSETS.load_asset(path)

    changes = []
    for key, value in values.items():
        old = readable(asset.get_editor_property(key))
        if old != readable(value):
            asset.set_editor_property(key, value)
            changes.append(f"{key} {old} -> {readable(value)}")
    for key, value in first_values.items():
        if value and (made or not asset.get_editor_property(key)):
            asset.set_editor_property(key, value)
            changes.append(key)
    if made or changes:
        if not ASSETS.save_loaded_asset(asset, False):
            unreal.log_error(f"Content: {path} could not be saved")
        log(("made " if made else "changed ") + asset.get_name() + ("" if made else ": " + "; ".join(changes)))
    return made or bool(changes)


def update_skill(entry):
    effect = entry["effect"]
    values = {
        "display_name": entry["name"],
        "text": entry["text"],
        "allowed_classes": classes(entry),
        "is_spell": entry["spell"],
        "target": choice(unreal.SkillTarget, entry["target"]),
        "effect": choice(unreal.SkillEffect, effect["type"]),
        "cooldown": entry["cooldown"],
        "uses_per_battle": entry["usesPerBattle"],
    }
    if entry["target"] != "Self":
        values["range"] = entry["range"]
        values["radius"] = entry["radius"]
        values["cone"] = entry.get("cone", False)
        values["line"] = entry.get("line", False)
        values["around_user"] = entry.get("aroundUser", False)
        values["jumps"] = entry.get("jumps", 0)
        if values["jumps"]:
            values["jump_range"] = entry["jumpRange"]
    if effect["type"] == "Buff":
        values["buff_stat"] = choice(unreal.UnitStat, effect["stat"])
        if effect["stat"] not in FIXED_STRENGTH:
            values["buff_amount"] = effect["amount"]
        values["buff_turns"] = effect["turns"]
        values["extra_buffs"] = stat_bonuses(entry.get("extraBuffs", []))
    else:
        if "power" in effect:
            values["power"] = effect["power"]
        if "weaponPercent" in effect:
            values["damage_percent"] = effect["weaponPercent"]
    if effect["type"] == "Damage":
        values["element"] = choice(unreal.Element, effect.get("element") or "None")
        values["push"] = entry.get("push", 0)
        values["hit_debuffs"] = stat_bonuses(entry.get("hitDebuffs", []))

    first_values = {}
    add_icon(entry, values, first_values)
    path = SKILLS + entry["id"]
    if entry["id"] in LOOKS_LIKE and not ASSETS.does_asset_exist(path):
        first_values["visuals"] = ASSETS.load_asset(SKILLS + LOOKS_LIKE[entry["id"]]).get_editor_property("visuals")
    return update(path, unreal.Skill, values, first_values)


def equipment_values(entry, skills):
    """What weapons and attunements have in common."""
    def bonuses(kind):
        return stat_bonuses(effect for effect in entry["effects"] if effect["type"] == kind)

    return {
        "display_name": entry["name"],
        "rarity": entry["rarity"],
        "allowed_classes": classes(entry),
        "text": entry["text"],
        "buffs": bonuses("Buff"),
        "skill_buffs": skill_bonuses(entry),
        "attunement_buffs": attunement_bonuses(entry),
        "hit_debuffs": bonuses("HitDebuff"),
        "skills": skills,
    }


def update_attunement(entry, skills):
    values = equipment_values(entry, skills)
    values["element"] = choice(unreal.Element, entry.get("element") or "None")
    values["extra_slots"] = sum(effect["amount"] for effect in entry["effects"] if effect["type"] == "ExtraSlots")
    first_values = {}
    add_icon(entry, values, first_values)
    return update(ATTUNEMENTS + entry["id"], unreal.Attunement, values, first_values)


def update_weapon(entry, skills):
    assert all(effect["type"] != "ExtraSlots" for effect in entry["effects"]), (
        f'{entry["name"]}: only an attunement can have ExtraSlots')
    values = equipment_values(entry, skills)
    values["attack"] = entry["attack"]
    values["reach"] = entry["reach"]
    values["element"] = choice(unreal.Element, entry["element"] or "None")
    values["elemental_damage"] = entry["elementalDamage"]
    first_values = {"held_model": find_held_model(entry["id"])}
    add_icon(entry, values, first_values)
    path = WEAPONS + entry["id"]
    if entry["id"] in WEAPON_LOOKS_LIKE and not ASSETS.does_asset_exist(path):
        first_values["visuals"] = ASSETS.load_asset(WEAPONS + WEAPON_LOOKS_LIKE[entry["id"]]).get_editor_property("visuals")
    return update(path, unreal.Weapon, values, first_values)


def is_playing():
    """While the game plays in the editor, scripts can neither find nor save assets."""
    editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    return bool(editor) and editor.is_in_play_in_editor()


def main():
    if is_playing():
        unreal.log_error("Content: stop the game first. Nothing was changed.")
        return

    changed, same, skipped = 0, 0, []
    skill_paths = {}  # by the name that equipment uses
    for entry in read_list("Skills"):
        if entry["ownIdea"]:
            skipped.append(f'{entry["name"]} (needs code)')
            continue
        if update_skill(entry):
            changed += 1
        else:
            same += 1
        skill_paths[entry["name"]] = SKILLS + entry["id"]

    allowed = rarities()
    equipment = [(entry, update_attunement) for entry in read_list("Attunements")]
    equipment += [(entry, update_weapon) for entry in read_list("Weapons")]
    for entry, update_entry in equipment:
        assert entry["rarity"] in allowed, f'{entry["name"]}: there is no rarity {entry["rarity"]}'
        wanted = [effect["skill"] for effect in entry["effects"] if effect["type"] == "Skill"]
        missing = [name for name in wanted if name not in skill_paths]
        if entry["ownIdea"] or missing:
            skipped.append(f'{entry["name"]} (needs {", ".join(missing) or "code"})')
            continue
        if update_entry is update_attunement and not entry["effects"]:
            skipped.append(f'{entry["name"]} (has no effects yet)')
            continue
        if update_entry(entry, [ASSETS.load_asset(skill_paths[name]) for name in wanted]):
            changed += 1
        else:
            same += 1

    log(f"{changed} made or changed, {same} already right, {len(skipped)} left out: {', '.join(skipped)}")


main()
