#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Battle/ActionVisuals.h"
#include "Battle/BattlefieldGenerator.h"
#include "Battle/BattleTypes.h"
#include "Campaign/Campaign.h"
#include "Grid/HexCoord.h"
#include "Grid/ObstacleType.h"
#include "BattleManager.generated.h"

class AHexGridActor;
class UAttunement;
class UAttunementWidget;
class UEquipment;
class ABattleUnit;
class UUserWidget;
class UWidget;
class UStaticMesh;
class USkill;
class USkillButtonWidget;
class UBattleAnimator;
class UCampaignEvent;
class UCampaignEventWidget;
class UCampaignMapWidget;
class UObstacleTooltipWidget;
class URaiderParts;
class UTexture2D;
struct FAttunementCharacter;
struct FMapCharacter;

// Sets up a battle from a lineup and keeps track of the units in it.
UCLASS()
class MYPROJECT_API ABattleManager : public AActor
{
    GENERATED_BODY()

public:
    ABattleManager();

    // Units of a team, optionally only the living ones.
    TArray<ABattleUnit*> GetUnits(EBattleTeam Team, bool bAliveOnly = true) const;

    // Selects the player's unit whose turn it is. Anything else clears the selection.
    void SelectUnit(ABattleUnit* Unit);
    ABattleUnit* GetSelectedUnit() const { return SelectedUnit; }

    // Called by the Move button: the next click chooses where to move.
    UFUNCTION(BlueprintCallable, Category = "Battle")
    void StartMove();

    // Every hex the selected unit can move to, with the steps needed to get there.
    // Units block the way, so the path goes around them. Empty if it cannot move.
    TMap<FHexCoord, int32> GetReachableHexes() const;

    // Moves the selected unit. Returns false, and changes nothing, if it cannot.
    bool MoveSelectedUnit(const FHexCoord& Coord);

    // Called by the Attack button: the next click chooses who to attack.
    UFUNCTION(BlueprintCallable, Category = "Battle")
    void StartAttack();

    // Every enemy the selected unit can attack. Empty if its action is used.
    TArray<ABattleUnit*> GetAttackTargets() const;

    // Attacks with the selected unit. Returns false, and changes nothing, if it cannot.
    bool AttackWithSelectedUnit(ABattleUnit* Target);

    // Called by the Skills button: opens or closes the list of skills.
    UFUNCTION(BlueprintCallable, Category = "Battle")
    void ToggleSkillList();

    bool IsSkillListOpen() const { return bSkillListOpen; }

    // Called by a skill button: the next click chooses the target. A skill
    // that only targets the user is used at once.
    void StartSkill(int32 Index);

    // Every unit the selected unit's skill can reach: within its range, or for
    // an area skill within its range plus radius. Empty if it cannot be used now.
    TArray<ABattleUnit*> GetSkillTargets(int32 Index) const;

    // The hexes that can be chosen for the skill: the targets' hexes, or for an
    // area skill every hex in range whose area would hit someone. For a cone
    // or a line, every hex on a side where it would hit someone.
    TArray<FHexCoord> GetSkillHexes(int32 Index) const;

    // Who the skill would hit if this hex is chosen, the unit on the hex first.
    // Empty if it cannot be chosen.
    TArray<ABattleUnit*> GetUnitsHitAt(int32 Index, const FHexCoord& Hex) const;

    // The hexes that a unit's cone or line covers when it is aimed towards a hex: those
    // in the grid without an obstacle, and not behind a tall one.
    TArray<FHexCoord> GetShapeHexes(const ABattleUnit& User, const USkill& Skill, const FHexCoord& Towards) const;

    // Who a skill goes on to after its first target: the nearest of the same
    // team, without a tall obstacle in between if it is aimed at enemies.
    TArray<ABattleUnit*> GetJumpTargets(const USkill& Skill, const ABattleUnit& First) const;

    // Pushes everyone that the skill hurt away from its user, as far as nothing
    // is in the way. Amounts is the damage each of them took.
    void PushTargets(const ABattleUnit& User, const USkill& Skill, const TArray<ABattleUnit*>& Hit,
                     const TArray<int32>& Amounts) const;

    // After a weapon hit, or a skill that uses the weapon, on Hit[0], which was
    // at this hex: the user's Spread also hurts the units next to it, of the
    // same team. Adds them to Hit, and a message for each. Skill is null for an attack.
    void SpreadHit(const ABattleUnit& User, const USkill* Skill, const FHexCoord& At, int32 Damage,
                   TArray<ABattleUnit*>& Hit, TArray<FString>& Messages) const;

    // Uses a skill of the selected unit on a hex. Returns false, and changes
    // nothing, if it cannot.
    bool UseSkillAt(int32 Index, const FHexCoord& Hex);

    // The same, on a unit's hex.
    bool UseSkillWithSelectedUnit(int32 Index, ABattleUnit* Target);

    // True if the selected unit can drink a potion: there is one, it is hurt,
    // and its action is not used.
    bool CanDrinkPotion() const;

    // Called by the potion button: the selected unit drinks one as its action.
    // Returns false, and changes nothing, if it cannot.
    UFUNCTION(BlueprintCallable, Category = "Battle")
    bool DrinkPotion();

    // True if the selected unit can drink a cleanse flask: there is one, it has
    // a debuff, and its action is not used.
    bool CanDrinkCleanseFlask() const;

    // Called by the cleanse flask button: the selected unit drinks one as its
    // action, and loses its debuffs. Returns false, and changes nothing, if it cannot.
    UFUNCTION(BlueprintCallable, Category = "Battle")
    bool DrinkCleanseFlask();

    // Called by the End Turn button: the next unit's turn starts.
    UFUNCTION(BlueprintCallable, Category = "Battle")
    void EndTurn();

    // Every living unit in the order they act: highest initiative first.
    // On a tie allies go before enemies, then the order of the lineup is used.
    TArray<ABattleUnit*> GetTurnOrder() const;

    // The player's unit whose turn it is, or null.
    ABattleUnit* GetActiveUnit() const { return ActiveUnit; }

    EBattleResult GetResult() const { return BattleResult; }

    // Makes a random battlefield and places the units on it: the lineup's
    // allies, and as many random enemies. The same seed gives the same battle.
    // The first turn starts when StartNextTurn is called.
    void SetupRandomBattle(int32 Seed);

    // Makes a random battle behind the map, and folds the map up.
    void StartMapBattle();

    // Heals the whole party between battles, fallen characters too.
    void HealParty(int32 Percent);

    // Hurts the whole party between battles. Everyone keeps at least 1 health,
    // and nothing happens to fallen characters.
    void HurtParty(int32 Percent);

    // The same, but everyone loses this much health instead of a percentage.
    void DamageParty(int32 Damage);

    // Heals the character that has lost the most health to full, between
    // battles. That can be a fallen one. On a tie, the first in the lineup.
    void HealMostDamaged();

    // The lineup entry of the first character that can use the skill and does
    // not have it yet, also a fallen one. INDEX_NONE if there is none.
    int32 FindLearner(const USkill* Skill) const;

    // Gives the skill to that character for the rest of the campaign.
    void LearnSkill(USkill* Skill);

    // The obstacle under the mouse, for its tooltip. Returns false if there is
    // none, or if the mouse is on a button.
    bool GetObstacleUnderMouse(EObstacleType& OutType) const;

    // The hexes walked through to get to End, which is the last one. Paths is
    // what FindPaths gave: every hex with the steps needed to get there.
    static TArray<FHexCoord> TracePath(const TMap<FHexCoord, int32>& Paths, const FHexCoord& End);

    // Only while a ranged attack or skill is being aimed: its arrow follows the mouse.
    virtual void Tick(float DeltaSeconds) override;

protected:
    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, Category = "Battle")
    TObjectPtr<AHexGridActor> Grid;

    // Who takes part in the battle and where they start.
    UPROPERTY(EditAnywhere, Category = "Battle")
    TArray<FBattleUnitSpawn> Lineup;

    // On: the game starts on the campaign map, and its battles are random.
    // Off: the battle in the lineup starts at once, on the grid as it is.
    UPROPERTY(EditAnywhere, Category = "Battle|Random")
    bool bStartOnCampaignMap = false;

    UPROPERTY(EditAnywhere, Category = "Battle|Random")
    FBattlefieldSettings RandomBattlefield;

    // What a random enemy can be: a class with its weapon and skills. The team,
    // column and row are not used. Empty: the enemies of the lineup are used.
    UPROPERTY(EditAnywhere, Category = "Battle|Random")
    TArray<FBattleUnitSpawn> RandomEnemies;

    // The enemies of the first places on the campaign map: easy ones. Set up
    // like Random Enemies. Empty: those are used from the start.
    UPROPERTY(EditAnywhere, Category = "Battle|Random")
    TArray<FBattleUnitSpawn> EarlyEnemies;

    // How many places, counted from the start of the campaign, use them.
    UPROPERTY(EditAnywhere, Category = "Battle|Random", meta = (ClampMin = "0"))
    int32 EarlySteps = 3;

    // How many places after those mix both: half of the enemies, rounded down,
    // are Random Enemies, and the others Early Enemies.
    UPROPERTY(EditAnywhere, Category = "Battle|Random", meta = (ClampMin = "0"))
    int32 MixedSteps = 3;

    // Who waits in the last place of the campaign, set up like Random Enemies.
    // It starts the battle alone. If there are several, one is picked at
    // random. Empty: the last battle is like the others.
    UPROPERTY(EditAnywhere, Category = "Battle|Boss")
    TArray<FBattleUnitSpawn> Bosses;

    // How many Early Enemies the boss calls when it gets angry, which happens
    // once: at the start of its first turn with half its health or less.
    UPROPERTY(EditAnywhere, Category = "Battle|Boss", meta = (ClampMin = "0"))
    int32 BossHelpers = 2;

    // What the boss gets when it is angry.
    UPROPERTY(EditAnywhere, Category = "Battle|Boss")
    TArray<FStatBonus> BossAnger = { { EUnitStat::Attack, 2, 0 } };

    // How much a rest on the campaign map heals, in percent of the maximum
    // health. Rounded down.
    UPROPERTY(EditAnywhere, Category = "Battle|Random", meta = (ClampMin = "0", ClampMax = "100"))
    int32 RestHealPercent = 30;

    // How many potions the party has. Set here how many it starts with.
    UPROPERTY(EditAnywhere, Category = "Battle|Potions", meta = (ClampMin = "0"))
    int32 Potions = 0;

    // How much a potion heals, in percent of the maximum health. Rounded down.
    UPROPERTY(EditAnywhere, Category = "Battle|Potions", meta = (ClampMin = "0", ClampMax = "100"))
    int32 PotionHealPercent = 30;

    // Attunements that the party has but nobody wears. There is no limit.
    UPROPERTY(EditAnywhere, Category = "Battle|Attunements")
    TArray<TObjectPtr<UAttunement>> AttunementBag;

    // The same for weapons that nobody holds.
    UPROPERTY(EditAnywhere, Category = "Battle|Attunements")
    TArray<TObjectPtr<UWeapon>> WeaponBag;

    // The weapons and attunements that can be found after a victory.
    UPROPERTY(EditAnywhere, Category = "Battle|Attunements")
    TArray<TObjectPtr<UEquipment>> EquipmentFinds;

    // What drinking a potion in battle looks like.
    UPROPERTY(EditAnywhere, Category = "Battle|Potions")
    FActionVisuals PotionVisuals;

    // How many cleanse flasks the party has. Set here how many it starts with.
    UPROPERTY(EditAnywhere, Category = "Battle|Potions", meta = (ClampMin = "0"))
    int32 CleanseFlasks = 0;

    // What drinking a cleanse flask in battle looks like.
    UPROPERTY(EditAnywhere, Category = "Battle|Potions")
    FActionVisuals CleanseVisuals;

    // The events that can happen at a question mark. The rarity is decided
    // first, with the chances in UCampaignSettings, and then one of the events
    // with that rarity is picked at random.
    UPROPERTY(EditAnywhere, Category = "Battle|Events")
    TArray<TObjectPtr<UCampaignEvent>> Events;

    // The picture of the campaign map, and of the places on it.
    UPROPERTY(EditAnywhere, Category = "Battle|UI")
    TObjectPtr<UTexture2D> CampaignMapTexture;

    UPROPERTY(EditAnywhere, Category = "Battle|UI")
    TObjectPtr<UTexture2D> BattleIcon;

    UPROPERTY(EditAnywhere, Category = "Battle|UI")
    TObjectPtr<UTexture2D> RestIcon;

    UPROPERTY(EditAnywhere, Category = "Battle|UI")
    TObjectPtr<UTexture2D> EventIcon;

    // The last place. Empty: Battle Icon.
    UPROPERTY(EditAnywhere, Category = "Battle|UI")
    TObjectPtr<UTexture2D> BossIcon;

    // On the potion button in a battle, and on the campaign map.
    UPROPERTY(EditAnywhere, Category = "Battle|UI")
    TObjectPtr<UTexture2D> PotionIcon;

    // On the cleanse flask button in a battle.
    UPROPERTY(EditAnywhere, Category = "Battle|UI")
    TObjectPtr<UTexture2D> CleanseIcon;

    // Units spawned for this battle (filled at runtime).
    UPROPERTY(VisibleInstanceOnly, Category = "Battle")
    TArray<TObjectPtr<ABattleUnit>> Units;

    // The unit of each entry in Lineup, or null if it was not placed.
    UPROPERTY(Transient)
    TArray<TObjectPtr<ABattleUnit>> LineupUnits;

    // Widget with the action buttons, shown while a unit is selected.
    UPROPERTY(EditAnywhere, Category = "Battle|UI")
    TSubclassOf<UUserWidget> ActionMenuClass;

    // Shown on the buttons instead of their text. A button without one keeps
    // its text.
    UPROPERTY(EditAnywhere, Category = "Battle|UI")
    TObjectPtr<UTexture2D> MoveIcon;

    UPROPERTY(EditAnywhere, Category = "Battle|UI")
    TObjectPtr<UTexture2D> AttackIcon;

    UPROPERTY(EditAnywhere, Category = "Battle|UI")
    TObjectPtr<UTexture2D> SkillsIcon;

    UPROPERTY(EditAnywhere, Category = "Battle|UI")
    TObjectPtr<UTexture2D> EndTurnIcon;

    // Plays moves, attacks and skills, one after another.
    UPROPERTY(VisibleAnywhere, Category = "Battle|Visuals")
    TObjectPtr<UBattleAnimator> Animator;

    // The model of each class in parts, so that it can be animated.
    UPROPERTY(EditAnywhere, Category = "Battle|Visuals")
    TMap<EUnitClass, TObjectPtr<URaiderParts>> ClassParts;

    // Still models, for classes without parts. A class with neither is shown
    // as a cylinder.
    UPROPERTY(EditAnywhere, Category = "Battle|Visuals")
    TMap<EUnitClass, TObjectPtr<UStaticMesh>> ClassModels;

    // The unit the player has selected, or null.
    UPROPERTY(VisibleInstanceOnly, Transient, Category = "Battle")
    TObjectPtr<ABattleUnit> SelectedUnit;

    // The player's unit whose turn it is, or null.
    UPROPERTY(VisibleInstanceOnly, Transient, Category = "Battle")
    TObjectPtr<ABattleUnit> ActiveUnit;

    // Units that have not had their turn in this round yet, next one first.
    UPROPERTY(VisibleInstanceOnly, Transient, Category = "Battle")
    TArray<TObjectPtr<ABattleUnit>> WaitingUnits;

    // In one round every unit gets one turn.
    UPROPERTY(VisibleInstanceOnly, Transient, Category = "Battle")
    int32 Round = 0;

    UPROPERTY(VisibleInstanceOnly, Transient, Category = "Battle")
    EBattleResult BattleResult = EBattleResult::Ongoing;

private:
    // Lets the tests set up a battle without a level.
    friend class FBattleSelectUnitTest;
    friend class FBattleMoveUnitTest;
    friend class FBattleAttackUnitTest;
    friend class FBattleTurnOrderTest;
    friend class FBattleMonsterTurnTest;
    friend class FBattleSmartTurnTest;
    friend class FBattleResultTest;
    friend class FBattleLineupTest;
    friend class FBattleSkillTest;
    friend class FBattleAreaSkillTest;
    friend class FBattleAnimationTest;
    friend class FBattleRandomTest;
    friend class FBattleObstacleTest;
    friend class FBattleAimArrowTest;
    friend class FCampaignEventTest;
    friend class FBattlePotionTest;
    friend class FCampaignAttunementTest;
    friend class FCampaignEquipmentTest;
    friend class FCampaignWeaponTest;
    friend class FBattleDebuffTest;
    friend class FBattleSpecialBuffTest;
    friend class FContentSkillsTest;
    friend class FBattleConeSkillTest;
    friend class FBattleJumpSkillTest;
    friend class FBattleSkillDebuffTest;
    friend class FBattleLineSkillTest;
    friend class FBattlePushSkillTest;
    friend class FBattleBossTest;
    friend class FBattleSynergyTest;
    friend class FBattleSpreadTest;

    // Shows the campaign map. Returns false if it cannot.
    bool ShowCampaignMap();

    // The places of this campaign, and where the party is.
    FCampaign Campaign;

    // A place was chosen on the campaign map: starts its battle, or rests.
    void GoToPlace(int32 Place);

    // How many of a battle's enemies are Early Enemies where the party is now.
    int32 GetNumEarlyEnemies(int32 NumEnemies) const;

    // The poison and bleed of a unit whose turn starts. Shows what they do.
    void SufferDebuffs(ABattleUnit& Unit);

    // The party is at a question mark: picks an event and starts it.
    void MeetUnknown();

    // Shows an event. The party cannot go on until a choice is made.
    void StartEvent(UCampaignEvent* Event);

    // A choice was made in the event: carries it out, and shows the map again.
    void FinishEvent(int32 Choice);

    // After a victory: shows the map, and the page that waited for it, if any.
    void ReturnToMap();

    // Each character's health for the campaign map, e.g. "Warrior 21/30", and
    // whether it can drink a potion.
    TArray<FMapCharacter> GetPartyOnMap() const;

    // Shows the party's place, health and potions on the campaign map, if it is open.
    void UpdateCampaignMap();

    // A character was chosen on the campaign map: it drinks a potion there.
    // Takes its entry in the lineup.
    void GivePotion(int32 Entry);

    // Opens the attunement screen on top of the campaign map.
    void OpenAttunements();

    // Shows who wears what on that screen, if it is there.
    void UpdateAttunements();
    TArray<FAttunementCharacter> GetPartyAttunements() const;

    // Attunements can be changed any time on the map, but not during a battle or an event.
    bool CanChangeAttunements() const;

    // From the bag to a character's first free slot. Takes its entry in the
    // lineup. Returns false, and changes nothing, if it cannot wear it.
    bool PutOnAttunement(int32 Entry, int32 BagIndex);

    // From a character's slot to the bag. Those after it move up one slot.
    bool TakeOffAttunement(int32 Entry, int32 Slot);

    // Gives a character a weapon from the bag, and puts the one it held in its
    // place. Returns false, and changes nothing, if it cannot use it.
    bool SwapWeapon(int32 Entry, int32 BagIndex);

    // After a victory on the campaign map, maybe finds a potion or a cleanse
    // flask. Returns the text to show, or an empty one if nothing was found.
    FString FindPotion();

    // The same for equipment, on its own chance. What is found goes in the bag:
    // something that a character can use and that the party does not have yet.
    FString FindEquipment();

    // True if a character uses it or if it is in the bag.
    bool HasEquipment(const UEquipment* Equipment) const;

    // Shows a unit drinking something, and then the message.
    void ShowDrink(ABattleUnit& Unit, const FString& Message, const FActionVisuals& Visuals);

    // Runs after a victory, until the campaign map is shown again.
    FTimerHandle MapTimer;

    // Removes the units and the result of the last battle, before a new one.
    void ClearBattle();

    // Writes the party's health in the lineup, for the campaign's next battle.
    void KeepWounds();

    void SpawnLineup();

    // Puts one unit on a hex, which must be free.
    ABattleUnit* SpawnUnit(const FBattleUnitSpawn& Entry, const FHexCoord& Coord);

    // The boss of this battle, or null, and whom it will call. BossCalls is
    // empty once it has.
    UPROPERTY(Transient)
    TObjectPtr<ABattleUnit> Boss;

    UPROPERTY(Transient)
    TArray<FBattleUnitSpawn> BossCalls;

    bool bBossAngry = false;

    // At the start of a unit's turn: if it is the boss, and has half its health
    // or less for the first time, it gets angry and calls its helpers.
    void AngerBoss(ABattleUnit& Unit);

    // True if a team may start in this column: allies in the left half of the
    // grid, enemies in the right half. The middle column of an odd width is in neither.
    bool IsInStartArea(EBattleTeam Team, int32 Column) const;

    // Goes to the next unit of the player, starting a new round when needed.
    // Enemies on the way take their turns at once.
    void StartNextTurn();

    // Turns the animations on. Without this every action is shown at once.
    void SetupAnimator();

    // Goes on with the enemies' turns, or gives the buttons back to the player.
    void HandleAnimationsFinished();

    // Walks a unit along a path of hexes on screen.
    void ShowMove(ABattleUnit& Unit, const TArray<FHexCoord>& Path);

    // Call before the rules change these units (the user too) and ShowAction, so that they
    // still look the same until the action lands.
    void HoldVisuals(const TArray<ABattleUnit*>& Targets) const;

    // Shows an attack, or a skill if it is not null, aimed at a hex. There is
    // one message per target. Thorns is the damage the user took from them.
    // HitAt is where each target stood when it was hit, if it may have been
    // pushed since. It then slides from there to its hex.
    void ShowAction(ABattleUnit& User, const USkill* Skill, const FHexCoord& Hex,
                    const TArray<ABattleUnit*>& Targets, const TArray<FString>& Messages, int32 Thorns,
                    const TArray<FHexCoord>& HitAt = {});

    // After an attack or skill of the player: updates the buttons, and ends the
    // battle, or the turn if thorns defeated the unit.
    void FinishPlayerAction();

    // Puts the icons on the action menu's buttons.
    void SetupButtonIcons();

    // True after an enemy's turn, until its animations have ended.
    bool bTurnsWaiting = false;

    // Fills the hex of the unit whose turn it is, or clears it if there is none.
    void UpdateTurnHex() const;

    // Ends the battle if a whole side is defeated. Called after every action,
    // not only attacks, because a unit may be defeated in other ways.
    void CheckBattleEnd();

    // A monster gets close to the player's nearest unit and attacks it.
    void TakeMonsterTurn(ABattleUnit& Monster);

    // A smart enemy defeats someone if it can. If not, a melee enemy with half
    // its health or less heals itself, and otherwise it attacks. It also uses
    // its weapon's ranged skills, and backs off after hitting from a distance.
    void TakeSmartTurn(ABattleUnit& Enemy);

    // The parts of an enemy's turn. Reach is that of what it will attack with.
    void GetClose(ABattleUnit& Enemy, int32 Reach);
    void BackOff(ABattleUnit& Enemy, int32 MaxSteps);

    // Hits the nearest unit in reach, with a skill or with the weapon if Skill
    // is INDEX_NONE. Returns false if nobody can be hit.
    bool HitNearestAlly(ABattleUnit& Enemy, int32 Skill, int32 Reach);
    void HitAlly(ABattleUnit& Enemy, int32 Skill, ABattleUnit& Target);

    // Uses a ready damage skill that hits everyone around the user, if that
    // hits at least 2. Returns false if it does not.
    bool HitAround(ABattleUnit& Enemy);

    // A unit that the enemy can defeat this turn, or null, and the hex to do it
    // from: the one that takes the fewest steps.
    ABattleUnit* FindKill(const ABattleUnit& Enemy, int32 Skill, int32 Reach,
                          FHexCoord& OutHex, int32& OutSteps) const;

    // Heals itself with whatever it has ready. Returns false if it has nothing.
    // Only skills for now: other ways to heal, such as potions, go in here.
    bool HealItself(ABattleUnit& Enemy);

    // Moves an enemy to a hex it can walk to in this many steps.
    void WalkEnemy(ABattleUnit& Enemy, const FHexCoord& Destination, int32 Steps);

    // The ready skill of its weapon that reaches furthest, if that is further
    // than the weapon itself. INDEX_NONE if there is none.
    int32 ChooseRangedSkill(const ABattleUnit& Enemy) const;

    // Every hex the unit could walk to within MaxSteps, with the steps needed.
    TMap<FHexCoord, int32> FindPaths(const ABattleUnit& Unit, int32 MaxSteps) const;

    // The hex where a monster ends its move. Its own hex if it should stay.
    FHexCoord ChooseMonsterHex(const ABattleUnit& Monster, int32 Reach, int32& OutSteps) const;

    // True if no tall obstacle stops a shot between two hexes.
    bool HasClearShot(const FHexCoord& From, const FHexCoord& To) const;

    // How far an enemy with this reach is from being able to attack from a hex:
    // 0 if it can hit someone, otherwise the hexes missing, and at least 1.
    int32 GetAttackGap(int32 Reach, const FHexCoord& Coord, ABattleUnit*& OutTarget) const;

    // The player's living unit closest to a hex, or null. Counts in a straight line.
    ABattleUnit* FindNearestAlly(const FHexCoord& Coord) const;

    // Shows the mouse cursor and listens for left clicks.
    void SetupMouseInput();
    void HandleClick();

    // Finds the grid hex under the mouse. Returns false if there is none.
    bool GetHexUnderMouse(FHexCoord& OutCoord) const;

    // Finds the unit under the mouse, by its body or its hex. Null if there is none.
    ABattleUnit* GetUnitUnderMouse() const;

    // Shows the action menu if a unit is selected, and hides it if not.
    // Also updates the steps on the Move button, and disables the buttons that
    // the unit cannot use.
    void UpdateActionMenu();

    // The living unit on a hex, or null.
    ABattleUnit* FindUnitAt(const FHexCoord& Coord) const;

    // Finds a part of the action menu by its name in the widget, or null.
    UWidget* GetMenuWidget(const TCHAR* Name) const;

    // True if the mouse is on an action button, even while it is disabled.
    bool IsMouseOnButton() const;

    // Leaves move or attack mode and removes the highlights.
    void StopChoosing();

    // Writes a message on screen and in the log.
    void ShowMessage(const FString& Message) const;

    // True after the Move button is pressed, until the next click.
    bool bChoosingMove = false;

    // True after the Attack button is pressed, until the next click.
    bool bChoosingAttack = false;

    // True after a skill button is pressed, until the next click.
    bool bChoosingSkill = false;
    int32 ChosenSkill = INDEX_NONE;

    // The highlighted hexes: where the attack or skill being aimed can be used.
    TArray<FHexCoord> AimHexes;

    FColor AimHighlight = FColor::Red;

    // Highlighted instead of AimHexes for what is under the mouse: the hexes of
    // a cone or a line, or everyone a jumping skill would hit. Empty if there is none.
    TArray<FHexCoord> AimPreview;

    // Highlights the hexes. A ranged attack or skill follows the mouse with an
    // arrow, and a cone or a line by turning.
    void StartAiming(const TArray<FHexCoord>& Hexes, const FColor& Highlight, bool bFollowMouse);

    // Points the arrow at a hex: orange if the attack or skill can be used
    // there, grey if not. Null removes the arrow. A cone is turned to the hex
    // instead, and grey if it hits nobody.
    void AimAt(const FHexCoord* Hex);

    // True while the list of skills is shown.
    bool bSkillListOpen = false;

    void CloseSkillList();

    // Fills the action menu's skill box with a button for each skill of the
    // selected unit, and updates their text and whether they can be pressed.
    void UpdateSkillButtons();

    UPROPERTY(Transient)
    TArray<TObjectPtr<USkillButtonWidget>> SkillButtons;

    // After the skills, in the same list.
    UPROPERTY(Transient)
    TObjectPtr<USkillButtonWidget> PotionButton;

    UPROPERTY(Transient)
    TObjectPtr<USkillButtonWidget> CleanseButton;

    // The unit the skill buttons were made for.
    UPROPERTY(Transient)
    TObjectPtr<ABattleUnit> SkillButtonsUnit;

    UPROPERTY(Transient)
    TObjectPtr<UCampaignMapWidget> CampaignMap;

    // Null until it is opened for the first time.
    UPROPERTY(Transient)
    TObjectPtr<UAttunementWidget> AttunementScreen;

    // The event the party is in, or null, and its screen.
    UPROPERTY(Transient)
    TObjectPtr<UCampaignEvent> CurrentEvent;

    UPROPERTY(Transient)
    TObjectPtr<UCampaignEventWidget> EventScreen;

    UPROPERTY(Transient)
    TObjectPtr<UObstacleTooltipWidget> ObstacleTooltip;

    // Created the first time a unit is selected, then reused.
    UPROPERTY(Transient)
    TObjectPtr<UUserWidget> ActionMenu;

    // The page that opens once the battle is won, or null.
    UPROPERTY(Transient)
    TObjectPtr<UCampaignEvent> PageAfterBattle;
};
