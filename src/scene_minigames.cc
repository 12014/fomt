#pragma implementation "scene_minigames.cc"
#include "prelude.h"
#include "scene_minigames.hh"
#include "game_scene.hh"
#include "game_state.hh"
#include "game_scene_return.hh"
#include "scene_animal_care_minigame.hh"
#include "scene_harvesting_minigame.hh"
#include "scene_watering_minigame.hh"
#include "scene_chicken_festival.hh"
#include "time_of_day.hh"

SceneTransitionOwner ChickenFestivalContestScene::Run()
{
    i32 index = save->farm.coop.GetContestAnimalIndex();
    if (index == -1)
        return SceneTransitionOwner(continuation);
    Chicken * chicken = save->farm.coop.GetChicken(index);
    if (chicken == nullptr)
        return SceneTransitionOwner(continuation);

    ChickenFestivalEntrant entrant;
    entrant.year = save->clock.calendar.GetYear(200);
    entrant.name = chicken->GetName();
    entrant.affection = chicken->GetAffection();
    // Keep the continuation and minigame lifetimes in their original registers.
    __asm__ volatile ("" : : : "r6");

    ChickenFestivalMinigameScene festival(entrant);
    festival.Run();
    if (festival.HasWon())
        chicken->SetFestivalWinner();
    static_cast<ReturnToGameScene *>(continuation.get())->request.chicken_festival_won = festival.HasWon();
    return SceneTransitionOwner(continuation.release());
}

SceneTransitionOwner HarvestSpriteAnimalCareScene::Run()
{
    HarvestSpriteAnimalCareSetup setup;
    switch (sprite_id)
    {
    case CHARACTER_STAID: setup.sprite_variant = 0; break;
    case CHARACTER_NAPPY: setup.sprite_variant = 2; break;
    case CHARACTER_BOLD: setup.sprite_variant = 3; break;
    case CHARACTER_CHEF: setup.sprite_variant = 4; break;
    case CHARACTER_AQUA: setup.sprite_variant = 5; break;
    case CHARACTER_HOGGY: setup.sprite_variant = 6; break;
    case CHARACTER_TIMID: setup.sprite_variant = 1; break;
    }
    HarvestSprite * sprite = save->npcs.GetHarvestSpriteByCharacterId(sprite_id);
    setup.experience = sprite->GetMinigameExp(HarvestSprite::TASK_ANIMALS);
    HarvestSpriteAnimalCareUiScene ui(setup);
    ui.Run();
    bool succeeded = ui.Succeeded();
    sprite->SetPlayedMinigame(HarvestSprite::TASK_ANIMALS, succeeded);
    static_cast<ReturnToGameScene *>(continuation.get())->request.harvest_sprite_minigame_succeeded = succeeded;
    save->UpdateAnimalCareMinigameRecord(ui.GetScore());
    return SceneTransitionOwner(continuation.release());
}

SceneTransitionOwner HarvestSpriteHarvestingScene::Run()
{
    HarvestSpriteHarvestingSetup setup;
    switch (sprite_id)
    {
    case CHARACTER_STAID: setup.sprite_variant = 0; break;
    case CHARACTER_NAPPY: setup.sprite_variant = 2; break;
    case CHARACTER_BOLD: setup.sprite_variant = 3; break;
    case CHARACTER_CHEF: setup.sprite_variant = 4; break;
    case CHARACTER_AQUA: setup.sprite_variant = 5; break;
    case CHARACTER_HOGGY: setup.sprite_variant = 6; break;
    case CHARACTER_TIMID: setup.sprite_variant = 1; break;
    }
    HarvestSprite * sprite = save->npcs.GetHarvestSpriteByCharacterId(sprite_id);
    setup.experience = sprite->GetMinigameExp(HarvestSprite::TASK_HARVEST);
    HarvestSpriteHarvestingUiScene ui(setup);
    ui.Run();
    bool succeeded = ui.Succeeded();
    sprite->SetPlayedMinigame(HarvestSprite::TASK_HARVEST, succeeded);
    static_cast<ReturnToGameScene *>(continuation.get())->request.harvest_sprite_minigame_succeeded = succeeded;
    save->UpdateHarvestingMinigameRecord(ui.GetScore());
    return SceneTransitionOwner(continuation.release());
}

SceneTransitionOwner HarvestSpriteWateringScene::Run()
{
    HarvestSpriteWateringSetup setup;
    switch (sprite_id)
    {
    case CHARACTER_STAID: setup.sprite_variant = 0; break;
    case CHARACTER_NAPPY: setup.sprite_variant = 2; break;
    case CHARACTER_BOLD: setup.sprite_variant = 3; break;
    case CHARACTER_CHEF: setup.sprite_variant = 4; break;
    case CHARACTER_AQUA: setup.sprite_variant = 5; break;
    case CHARACTER_HOGGY: setup.sprite_variant = 6; break;
    case CHARACTER_TIMID: setup.sprite_variant = 1; break;
    }
    HarvestSprite * sprite = save->npcs.GetHarvestSpriteByCharacterId(sprite_id);
    setup.experience = sprite->GetMinigameExp(HarvestSprite::TASK_WATER);
    HarvestSpriteWateringUiScene ui(setup);
    ui.Run();
    bool succeeded = ui.Succeeded();
    sprite->SetPlayedMinigame(HarvestSprite::TASK_WATER, succeeded);
    static_cast<ReturnToGameScene *>(continuation.get())->request.harvest_sprite_minigame_succeeded = succeeded;
    save->UpdateWateringMinigameRecord(ui.GetScore());
    return SceneTransitionOwner(continuation.release());
}
