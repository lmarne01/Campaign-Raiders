"""Makes the event assets from Docs/Content/Events.json.

Run it in the Unreal Editor with:  Tools > Execute Python Script...
What it did is in the Output Log, on the lines that start with "Events:".

An event without an asset gets one, and an asset that differs from its entry is
changed to match it. A page gets its own asset, named after the event and the
page. New events are added to the BattleManager in the open level, which then
has to be saved. The picture of an asset that has one is left alone, and
nothing is ever deleted.

If there is a mistake in the list, or the game is playing in the editor, nothing
is changed.
"""

import json
import os
import re

import unreal

ROOT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
EVENTS = "/Game/Events/DA_Event_"
SKILLS = "/Game/Skills/DA_Skill_"
PICTURE = "/Game/UI/Events/T_Event_Placeholder"

# The class of each effect, and what can be set on it.
EFFECTS = {
    "DamageEveryone": ("EventDamageEffect", ["damage"]),
    "HealMostDamaged": ("EventHealMostDamagedEffect", []),
    "ChangeHealth": ("EventHealthEffect", ["percent"]),
    "LearnSkill": ("EventLearnSkillEffect", ["skill"]),
    "StartBattle": ("EventBattleEffect", []),
}


def log(text):
    unreal.log("Events: " + text)


def read_json(name):
    with open(os.path.join(ROOT, "Docs", "Content", name + ".json"), encoding="utf-8-sig") as f:
        return json.load(f)


def rarities():
    """The names of the rarities in the config file."""
    with open(os.path.join(ROOT, "Config", "DefaultGame.ini"), encoding="utf-8-sig") as f:
        return re.findall(r'^\+EventRarities=\(Name="(\w+)"', f.read(), re.M)


def find_mistakes(events, allowed_rarities, skills):
    """What is wrong in the list, as a list of texts."""
    mistakes = []
    ids = [event["id"] for event in events]
    if len(set(ids)) != len(ids):
        mistakes.append("two events have the same id")

    for event in events:
        def wrong(text):
            mistakes.append(f'{event["id"]}: {text}')

        if event["rarity"] not in allowed_rarities:
            wrong(f'there is no rarity {event["rarity"]}')
        pages = {page["id"]: page for page in event.get("pages", [])}
        if len(pages) != len(event.get("pages", [])):
            wrong("two pages have the same id")

        for page in [event, *pages.values()]:
            choices = page["choices"]
            for effect in page["startEffects"] + [e for c in choices for e in c["effects"]]:
                if effect["type"] not in EFFECTS:
                    wrong(f'the effect {effect["type"]} has to be built first')
                    continue
                for key in EFFECTS[effect["type"]][1]:
                    if key not in effect:
                        wrong(f'{effect["type"]} needs "{key}"')
                if "skill" in effect and effect["skill"] not in skills:
                    wrong(f'there is no skill {effect["skill"]}')
            if any(effect["type"] == "StartBattle" for effect in page["startEffects"]):
                wrong("StartBattle is only for a choice")
            for choice in choices:
                if choice.get("next") and choice["next"] not in pages:
                    wrong(f'there is no page {choice["next"]}')
                if choice.get("next") and any(effect["type"] == "StartBattle" for effect in choice["effects"]):
                    wrong(f'"{choice["label"]}" starts a battle, so it cannot have a next page')

        # Follow every way through the pages.
        reached = set()

        def follow(page, way):
            for choice in page["choices"]:
                name = choice.get("next")
                if name in way:
                    wrong(f"the page {name} leads back to itself")
                elif name in pages:
                    reached.add(name)
                    follow(pages[name], way + [name])

        follow(event, [])
        for name in pages:
            if name not in reached:
                wrong(f"nothing leads to the page {name}")
    return mistakes


def full_text(page):
    return "\n\n".join(text for text in (page["text"], page.get("effectText")) if text)


def wanted_effects(effects, skills):
    """Each effect as its class and values, to compare with those of an asset."""
    result = []
    for effect in effects:
        class_name, keys = EFFECTS[effect["type"]]
        values = {key: SKILLS + skills[effect[key]] if key == "skill" else effect[key] for key in keys}
        result.append((class_name, values))
    return result


def asset_effects(effects):
    result = []
    for effect in effects:
        class_name = effect.get_class().get_name() if effect else ""
        keys = next((keys for name, keys in EFFECTS.values() if name == class_name), [])
        values = {}
        for key in keys:
            value = effect.get_editor_property(key)
            values[key] = value.get_path_name().split(".")[0] if isinstance(value, unreal.Object) else value
        result.append((class_name, values))
    return result


def asset_values(asset):
    choices = [(str(choice.get_editor_property("label")), asset_effects(choice.get_editor_property("effects")),
                choice.get_editor_property("next")) for choice in asset.get_editor_property("choices")]
    return {
        "rarity": str(asset.get_editor_property("rarity")),
        "title": str(asset.get_editor_property("title")),
        "text": str(asset.get_editor_property("text")),
        "start_effects": asset_effects(asset.get_editor_property("start_effects")),
        "choices": choices,
    }


def make_effects(asset, effects):
    result = []
    for class_name, values in effects:
        effect = unreal.new_object(unreal.load_class(None, "/Script/MyProject." + class_name), asset)
        for key, value in values.items():
            effect.set_editor_property(key, unreal.EditorAssetLibrary.load_asset(value) if key == "skill" else value)
        result.append(effect)
    return result


def update_page(event, page, path, skills):
    """Makes the asset of an event or a page, and first those of the pages after
    it. Returns the asset, and how many were changed."""
    assets = unreal.EditorAssetLibrary
    pages = {other["id"]: other for other in event.get("pages", [])}
    changed = 0
    choices = []
    for choice in page["choices"]:
        following = None
        if choice.get("next"):
            following, count = update_page(event, pages[choice["next"]],
                                           f'{EVENTS}{event["id"]}_{choice["next"]}', skills)
            changed += count
        choices.append((choice["label"], wanted_effects(choice["effects"], skills), following))

    made = not assets.does_asset_exist(path)
    if made:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.CampaignEvent)
        folder, name = path.rsplit("/", 1)
        asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.CampaignEvent, factory)
    else:
        asset = assets.load_asset(path)

    wanted = {
        "rarity": event["rarity"],
        "title": page.get("title") or event["title"],
        "text": full_text(page),
        "start_effects": wanted_effects(page["startEffects"], skills),
        "choices": choices,
    }
    old = asset_values(asset)
    different = [key for key in wanted if wanted[key] != old[key]]
    for key in different:
        value = wanted[key]
        if key == "start_effects":
            value = make_effects(asset, value)
        elif key == "choices":
            value = []
            for label, effects, following in choices:
                choice = unreal.EventChoice()
                choice.set_editor_property("label", label)
                choice.set_editor_property("effects", make_effects(asset, effects))
                choice.set_editor_property("next", following)
                value.append(choice)
        asset.set_editor_property(key, value)
    if not asset.get_editor_property("background"):
        asset.set_editor_property("background", assets.load_asset(PICTURE))
        different.append("background")

    if made or different:
        if not assets.save_loaded_asset(asset, False):
            unreal.log_error(f"Events: {path} could not be saved")
        log(f'{"made" if made else "changed"} {asset.get_name()}: {", ".join(different)}')
        changed += 1
    return asset, changed


def add_to_level(events):
    """Adds the events that the open level does not have yet."""
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    managers = [actor for actor in actors if isinstance(actor, unreal.BattleManager)]
    if not managers:
        log("there is no BattleManager in the open level, so no event was added to it")
    for manager in managers:
        known = list(manager.get_editor_property("events"))
        new = [event for event in events if event not in known]
        if new:
            manager.set_editor_property("events", known + new)
            log("added to the level, which has to be saved now: " + ", ".join(event.get_name() for event in new))


def is_playing():
    """While the game plays in the editor, scripts can neither find nor save assets."""
    editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    return bool(editor) and editor.is_in_play_in_editor()


def main():
    if is_playing():
        unreal.log_error("Events: stop the game first. Nothing was changed.")
        return

    events = read_json("Events")["events"]
    skills = {skill["name"]: skill["id"] for skill in read_json("Skills")["skills"] if skill["id"]}
    mistakes = find_mistakes(events, rarities(), skills)
    if mistakes:
        for mistake in mistakes:
            unreal.log_error("Events: " + mistake)
        log("nothing was changed")
        return

    made = [update_page(event, event, EVENTS + event["id"], skills) for event in events]
    add_to_level([asset for asset, _ in made])
    log(f"{sum(count for _, count in made)} made or changed")


if __name__ == "__main__":
    main()
