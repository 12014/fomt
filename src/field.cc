#include "config.h"
#include "field.hh"
#include "field_data.hh"
#include "data/scripts/fomt_scripts.mary.h"

FieldPlot::FieldPlot()
    : soil_state(0), contents_type(0), contents_stage(0), growth_days(0), obstacle_durability(GetInitialObstacleDurability())
{
}

FieldPlot::FieldPlot(u32 soil, u32 type, u32 stage)
    : soil_state(soil), contents_type(type), contents_stage(stage), growth_days(0), obstacle_durability(GetInitialObstacleDurability())
{
}

// TODO: move those around

extern u16 const gFieldPlotUntilledGroundTiles[];
extern u16 const gFieldPlotTilledGroundTiles[];
extern u16 const gFieldPlotWateredGroundTiles[];

extern FieldPlotRenderData SHOULD_BE(const) gFieldPlotEmptyOverlayTiles;
extern FieldPlotRenderData SHOULD_BE(const) gFieldPlotSeededOverlayTiles;

u32 FieldPlot::GetInitialObstacleDurability() const
{
    u32 result = 1;

    if (GetContentsStage() != 0)
    {
        switch (contents_type)
        {
            case 0x1A:
                result = 6;
                break;

            case 0x1B:
            case 0x1C:
            case 0x1D:
            case 0x1E:
                result = 6;
                break;

            case 0x23:
            case 0x24:
            case 0x25:
            case 0x26:
                result = 6;
                break;

            case 0x1F:
            case 0x20:
            case 0x21:
            case 0x22:
                result = 3;
                break;
        }
    }

    return result;
}

bool FieldPlot::IsTerrainBlocking() const
{
    int val = contents_stage;

    switch (val)
    {
        case 0:
        case 1:
            return false;

        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            if (contents_type != 0x14)
                return true;

            return false;
    }

    return false;
}

MaryScriptId FieldPlot::GetInteractionScriptId() const
{
    int val = contents_stage;

    switch (val)
    {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            return EventScript_None;

        case 8:
            switch (contents_type)
            {
                case 0x1B:
                case 0x1C:
                case 0x1D:
                case 0x1E:
                    return EventScript_0972_LocationInteraction_InspectUncuttableStump;

                case 0x23:
                case 0x24:
                case 0x25:
                case 0x26:
                    return EventScript_0971_LocationInteraction_InspectUnbreakableStone;

                case 0x1F:
                case 0x20:
                case 0x21:
                case 0x22:
                    return EventScript_0970_LocationInteraction_InspectLargeStoneRequiresHigherHammerLevel;
            }

            return EventScript_None;
    }

    return EventScript_None;
}

void FieldPlot::SetSoilState(int soil)
{
    soil_state = soil;
}

void FieldPlot::SetContents(int type, int stage)
{
    contents_type = type;
    contents_stage = stage;
    obstacle_durability = GetInitialObstacleDurability();

    if (stage == 8 && GetSoilState() != 3)
    {
        soil_state = 0;
    }
}

u32 FieldPlot::TillSoil(bool sunny)
{
    u32 result = 0;

    u32 soil = GetSoilState();

    if (soil == 0)
    {
        if (GetContentsStage() == 0)
        {
            soil_state = sunny ? 1 : 2;
            contents_stage = 0;
            result = 1;
        }

        if (result == 1)
        {
            u32 r = rand() & 0xFF;

            if (r < 10)
            {
                result = 2;
            }
            else if ((r -= 10) < 3)
            {
                result = 4;
            }
            else if ((r -= 3) < 5)
            {
                result = 3;
            }
        }
    }
    else if (soil == 1 || soil == 2)
    {
        switch (GetContentsStage())
        {
            case 1:
                contents_stage = 0;
                result = 1;
                break;

            case 7:
                soil_state = sunny ? 1 : 2;
                contents_stage = 0;
                result = 1;
                break;

            case 8:
                result = 0;
                break;
        }
    }

    return result;
}

u32 FieldPlot::HitWithHammer(int power)
{
    if (GetContentsStage() == 0)
    {
        u32 soil = GetSoilState();

        if (soil == 1 || soil == 2)
            soil_state = 0;

        return 1;
    }

    int required_power, break_result;

    switch (contents_type)
    {
        default:
            return 0;

        case 0x16:
            required_power = 0;
            break_result = 3;
            break;

        case 0x18:
            required_power = 0;
            break_result = 5;
            break;

        case 0x19:
            required_power = 0;
            break_result = 6;
            break;

        case 0x1A:
            required_power = 3;
            break_result = 4;
            break;

        case 0x1F:
        case 0x20:
        case 0x21:
        case 0x22:
            required_power = 1;
            break_result = 7;
            break;

        case 0x23:
        case 0x24:
        case 0x25:
        case 0x26:
            required_power = 2;
            break_result = 8;
            break;
    }

    // note: inline?
    if (power - required_power > 0)
    {
        power = power - required_power;

        u32 const durability = obstacle_durability;
        if (power >= durability)
        {
            obstacle_durability = 0;
            contents_stage = 0;

            if (GetSoilState() != 3)
                soil_state = 0;

            return break_result;
        }
        else
        {
            obstacle_durability -= power;
        }
    }

    return 2;
}

u32 FieldPlot::HitWithAxe(int power)
{
    if (GetContentsStage() == 0)
        return 0;

    int required_power, break_result;

    switch (GetContentsType())
    {
        default:
            return 0;

        case 0x17:
            required_power = 0;
            break_result = 1;
            break;

        case 0x1B:
        case 0x1C:
        case 0x1D:
        case 0x1E:
            required_power = 1;
            break_result = 2;
            break;
    }

    // note: inline?
    if (power - required_power > 0)
    {
        power = power - required_power;

        u32 const durability = obstacle_durability;
        if (power >= durability)
        {
            obstacle_durability = 0;
            contents_stage = 0;

            if (GetSoilState() != 3)
                soil_state = 0;

            return break_result;
        }
        else
        {
            obstacle_durability -= power;
        }
    }

    return 3;
}

u32 FieldPlot::CutWithSickle()
{
    if (static_cast<int>(contents_stage) != 0)
    {
        if (GetContentsType() == 0x14)
        {
            if (static_cast<int>(contents_stage) == 5)
            {
                contents_stage = 7;
                growth_days = 0;
                return 1;
            }
        }
        else if (GetContentsType() != 0x15)
        {
            u32 soil = GetSoilState();

            if (soil == 1 || soil == 2)
            {
                if (static_cast<int>(contents_stage) == 6 || static_cast<int>(contents_stage) == 2 || static_cast<int>(contents_stage) == 3 || static_cast<int>(contents_stage) == 4 || static_cast<int>(contents_stage) == 5)
                {
                    contents_stage = 0;
                    return 2;
                }
            }
        }
        else
        {
            contents_stage = 0;
            return 2;
        }
    }

    return 0;
}

u32 FieldPlot::WaterSoil()
{
    if (GetSoilState() == 1)
    {
        soil_state = 2;
        return 1;
    }

    return 0;
}

void FieldPlot::PlantSeeds(int type)
{
    u32 soil = GetSoilState();

    if (soil == 1 || soil == 2)
    {
        if (GetContentsStage() == 0)
        {
            contents_stage = 1;
            contents_type = type;
            growth_days = 0;
        }
    }
}

RucksackItem FieldPlot::PickUpContents()
{
    switch (GetContentsStage())
    {
        case 5:
            switch (GetContentsType())
            {
                case 0x2:
                    contents_stage = 2;
                    growth_days = 4;
                    break;

                case 0x3:
                    contents_stage = 3;
                    growth_days = 6;
                    break;

                case 0x5:
                    contents_stage = 4;
                    growth_days = 6;
                    break;

                case 0x6:
                    contents_stage = 4;
                    growth_days = 11;
                    break;

                case 0x9:
                    contents_stage = 4;
                    growth_days = 15;
                    break;

                case 0xA:
                    contents_stage = 3;
                    growth_days = 6;
                    break;

                case 0xC:
                    contents_stage = 2;
                    growth_days = 3;
                    break;

                case 0xE:
                    contents_stage = 4;
                    growth_days = 5;
                    break;

                case 0x14:
                    return RucksackItem();

                default:
                    contents_stage = 0;
                    growth_days = 0;
                    break;
            }

            break;

        case 8:
            if (gFieldPlotTypeDefinitions[contents_type].result_item_id != 0xFF)
            {
                contents_stage = 0;
            }

            break;

        default:
            return RucksackItem();
    }

    fu16 id = gFieldPlotTypeDefinitions[GetContentsType()].result_item_id;

    if (id == 0xFF)
        return RucksackItem();

    if (GetContentsType() < 0xF)
        return RucksackItem(Food(id));
    else
        return RucksackItem(Article(id));
}

bool FieldPlot::CanPlaceArticle(Article const & article) const
{
    if (GetContentsStage() == 0)
    {
        switch (article.GetId())
        {
            case ITEM_ARTICLE_STONES:
            case ITEM_ARTICLE_BRANCHES:
            case ITEM_ARTICLE_LUMBER:
            case ITEM_ARTICLE_GOLDEN_LUMBER:
                return true;
        }
    }

    return false;
}

void FieldPlot::PlaceArticle(Article const & article)
{
    if (CanPlaceArticle(article))
    {
        switch (article.GetId())
        {
            case ITEM_ARTICLE_STONES:
                contents_type = 0x16;
                break;

            case ITEM_ARTICLE_LUMBER:
                contents_type = 0x18;
                break;

            case ITEM_ARTICLE_GOLDEN_LUMBER:
                contents_type = 0x1A;
                break;

            case ITEM_ARTICLE_BRANCHES:
                contents_type = 0x17;
                break;

            default:
                return;
        }

        contents_stage = 8;

        if (GetSoilState() != 3)
            soil_state = 0;

        obstacle_durability = GetInitialObstacleDurability();
    }
}

bool FieldPlot::HasLargeObstacle() const
{
    if (GetContentsStage() != 0)
    {
        switch (GetContentsType())
        {
            case 0x1B:
            case 0x1C:
            case 0x1D:
            case 0x1E:
            case 0x1F:
            case 0x20:
            case 0x21:
            case 0x22:
            case 0x23:
            case 0x24:
            case 0x25:
            case 0x26:
                return true;

            default:
                return false;
        }
    }

    return false;
}

void FieldPlot::DayUpdate(int weather, GameDate const & date)
{
    if (GetContentsStage() == 1)
    {
        switch (GetContentsType())
        {
            case 0x00:
            case 0x01:
            case 0x02:
            case 0x03:
            case 0x04:
            case 0x0F:
            case 0x13:
                if (date.season != 0)
                    contents_stage = 0;

                break;

            case 0x05:
            case 0x06:
            case 0x07:
            case 0x08:
            case 0x09:
            case 0x10:
                if (date.season != 1)
                    contents_stage = 0;

                break;

            case 0x0A:
            case 0x0B:
            case 0x0C:
            case 0x0D:
            case 0x0E:
            case 0x11:
            case 0x12:
                if (date.season != 2)
                    contents_stage = 0;

                break;
        }
    }

    if (GetContentsStage() != 0)
    {
        switch (GetContentsType())
        {
            case 0x00:
            case 0x01:
            case 0x02:
            case 0x03:
            case 0x04:
            case 0x0F:
            case 0x13:
            case 0x05:
            case 0x06:
            case 0x07:
            case 0x08:
            case 0x09:
            case 0x10:
            case 0x0A:
            case 0x0B:
            case 0x0C:
            case 0x0D:
            case 0x0E:
            case 0x11:
            case 0x12:
                switch (GetContentsStage())
                {
                    case 4:
                    case 3:
                    case 2:
                    case 1:
                        if (GetSoilState() == 2)
                        {
                            growth_days = growth_days + 1;

                            int r3 = GetContentsStage();

                            if (r3 != gFieldPlotGrowthStageTransitions[contents_type][growth_days])
                            {
                                contents_stage = gFieldPlotGrowthStageTransitions[contents_type][growth_days];
                            }
                        }

                        break;

                    case 5:
                        break;
                }

                break;

            case 0x14:
#if defined(REGION_JP) && !defined(BUGFIX)
                if (GetContentsStage() != 5)
#elif defined(BUGFIX) || defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                if (date.season != 3 && GetContentsStage() != 5)
#endif
                {
                    growth_days = growth_days + 1;

                    int r3 = GetContentsStage();

                    if (r3 == 7)
                        r3 = 1;

                    if (r3 != gFieldPlotGrowthStageTransitions[contents_type][growth_days])
                    {
                        contents_stage = gFieldPlotGrowthStageTransitions[contents_type][growth_days];
                    }
                }

                break;

            case 0x15:
            case 0x16:
            case 0x17:
            case 0x18:
            case 0x19:
            case 0x1A:
            case 0x1B:
            case 0x1C:
            case 0x1D:
            case 0x1E:
            case 0x1F:
            case 0x20:
            case 0x21:
            case 0x22:
            case 0x23:
            case 0x24:
            case 0x25:
            case 0x26:
                break;
        }
    }

    if (GetSoilState() == 2)
    {
        soil_state = 1;
    }

    FieldPlotWeatherRule const * weather_rule;

    switch (weather)
    {
        case 0:
        case 1:
        case 2:
        default:
            weather_rule = &gFieldPlotOrdinaryWeatherRules[date.season][weather == 0];
            break;

        case WEATHER_TYPHOON:
            weather_rule = &gFieldPlotTyphoonRules;
            break;

        case WEATHER_SNOWSTORM:
            weather_rule = &gFieldPlotSnowstormRules;
            break;
    }

    if (GetContentsStage() != 0)
    {
        if (GetContentsStage() == 1)
        {
            u32 r1 = (rand() >> 3) & 0xFF;

            if (r1 < weather_rule->seed_loss_weight)
                contents_stage = 0;
        }
        else if (GetContentsType() == 0x18)
        {
            u32 r1 = (rand() >> 3) & 0xFF;

            if (r1 < weather_rule->lumber_decay_weight)
                SetContents(0x19, 8);
        }
    }
    else if (GetSoilState() == 0 || GetSoilState() == 3)
    {
        int r1 = (rand() >> 3) & 0xFF;

        if (r1 < weather_rule->bare_soil_weed_weight)
            SetContents(0x15, 8);
        else if (r1 < weather_rule->bare_soil_stone_weight + weather_rule->bare_soil_weed_weight)
            SetContents(0x16, 8);
        else if (r1 < weather_rule->bare_soil_branch_weight + weather_rule->bare_soil_stone_weight + weather_rule->bare_soil_weed_weight)
            SetContents(0x17, 8);
    }
    else if (GetSoilState() == 1)
    {
        int r1 = (rand() >> 3) & 0xFF;

        if (r1 < weather_rule->tilled_soil_revert_weight)
            SetSoilState(0);
        else if (r1 < weather_rule->tilled_soil_weed_weight + weather_rule->tilled_soil_revert_weight)
            SetContents(0x15, 8);
        else if (r1 < weather_rule->tilled_soil_stone_weight + weather_rule->tilled_soil_weed_weight + weather_rule->tilled_soil_revert_weight)
            SetContents(0x16, 8);
    }

    if (weather == 0)
    {
        if (GetSoilState() == 2)
            SetSoilState(1);
    }
    else
    {
        if (GetSoilState() == 1)
            SetSoilState(2);
    }
}

void FieldPlot::OnSeasonChange(Season season)
{
    switch (season)
    {
        case 0:
            SetSoilState(0);

            if (GetContentsStage() != 0)
            {
                switch (contents_type)
                {
                    case 0x14:
                        contents_stage = 7;
                        soil_state = 1;
                        growth_days = 0;
                        break;

                    case 0x00:
                    case 0x01:
                    case 0x02:
                    case 0x03:
                    case 0x04:
                    case 0x05:
                    case 0x06:
                    case 0x07:
                    case 0x08:
                    case 0x09:
                    case 0x0A:
                    case 0x0B:
                    case 0x0C:
                    case 0x0D:
                    case 0x0E:
                    case 0x0F:
                    case 0x10:
                    case 0x11:
                    case 0x12:
                    case 0x13:
                    case 0x15:
                        contents_stage = 0;
                        break;

                    case 0x16:
                    case 0x17:
                    case 0x18:
                    case 0x19:
                    case 0x1A:
                    case 0x1B:
                    case 0x1C:
                    case 0x1D:
                    case 0x1E:
                    case 0x1F:
                    case 0x20:
                    case 0x21:
                    case 0x22:
                    case 0x23:
                    case 0x24:
                    case 0x25:
                    case 0x26:
                        break;
                }
            }

            if (soil_state == 0 && contents_stage == 0)
            {
                u32 r0 = (rand() >> 3) & 0xFF;

                if (r0 < 10)
                    SetContents(0x15, 8);
            }

            break;

        case 1:
            if (GetContentsStage() != 0)
            {
                switch (contents_type)
                {
                    case 0x00:
                    case 0x01:
                    case 0x02:
                    case 0x03:
                    case 0x04:
                    case 0x0F:
                    case 0x13:
                        if (GetContentsStage() == 1)
                            contents_stage = 0;
                        else
                            contents_stage = 6;

                        soil_state = 1;

                        break;

                    case 0x05:
                    case 0x06:
                    case 0x07:
                    case 0x08:
                    case 0x09:
                    case 0x0A:
                    case 0x0B:
                    case 0x0C:
                    case 0x0D:
                    case 0x0E:
                    case 0x10:
                    case 0x11:
                    case 0x12:
                        contents_stage = 0;
                        soil_state = 1;
                        break;

                    case 0x14:
                    case 0x15:
                    case 0x16:
                    case 0x17:
                    case 0x18:
                    case 0x19:
                    case 0x1A:
                    case 0x1B:
                    case 0x1C:
                    case 0x1D:
                    case 0x1E:
                    case 0x1F:
                    case 0x20:
                    case 0x21:
                    case 0x22:
                    case 0x23:
                    case 0x24:
                    case 0x25:
                    case 0x26:
                        break;
                }
            }

            break;

        case 2:
            if (GetContentsStage() != 0)
            {
                switch (contents_type)
                {
                    case 0x05:
                    case 0x06:
                    case 0x07:
                    case 0x08:
                    case 0x09:
                    case 0x10:
                        if (GetContentsStage() == 1)
                            contents_stage = 0;
                        else
                            contents_stage = 6;

                        soil_state = 1;
                        break;

                    case 0x00:
                    case 0x01:
                    case 0x02:
                    case 0x03:
                    case 0x04:
                    case 0x0F:
                    case 0x0A:
                    case 0x0B:
                    case 0x0C:
                    case 0x0D:
                    case 0x0E:
                    case 0x11:
                    case 0x12:
                    case 0x13:
                        contents_stage = 0;
                        soil_state = 1;
                        break;

                    case 0x14:
                    case 0x15:
                    case 0x16:
                    case 0x17:
                    case 0x18:
                    case 0x19:
                    case 0x1A:
                    case 0x1B:
                    case 0x1C:
                    case 0x1D:
                    case 0x1E:
                    case 0x1F:
                    case 0x20:
                    case 0x21:
                    case 0x22:
                    case 0x23:
                    case 0x24:
                    case 0x25:
                    case 0x26:
                        break;
                }
            }

            break;

        case 3:
            soil_state = 3;

            if (GetContentsStage() != 0)
            {
                switch (contents_type)
                {
                    case 0x14:
#if defined(BUGFIX) || defined(REGION_US) || defined(REGION_EU) || defined(REGION_DE)
                        contents_stage = 7;
                        growth_days = 0;
#endif
                        break;

                        if (GetContentsStage() != 1)
                        {
                            contents_stage = 6;
                            soil_state = 1;
                        }
                        else
                        {
                            contents_stage = 0;
                            soil_state = 1;
                        }

                        break;

                    case 0x00:
                    case 0x01:
                    case 0x02:
                    case 0x03:
                    case 0x04:
                    case 0x0F:
                    case 0x05:
                    case 0x06:
                    case 0x07:
                    case 0x08:
                    case 0x09:
                    case 0x0A:
                    case 0x0B:
                    case 0x0C:
                    case 0x0D:
                    case 0x0E:
                    case 0x10:
                    case 0x11:
                    case 0x12:
                    case 0x13:
                    case 0x15:
                        contents_stage = 0;
                        break;

                    case 0x16:
                    case 0x17:
                    case 0x18:
                    case 0x19:
                    case 0x1A:
                    case 0x1B:
                    case 0x1C:
                    case 0x1D:
                    case 0x1E:
                    case 0x1F:
                    case 0x20:
                    case 0x21:
                    case 0x22:
                    case 0x23:
                    case 0x24:
                    case 0x25:
                    case 0x26:
                        break;
                }
            }

            break;
    }
}

u16 const * FieldPlot::GetGroundTiles() const
{
    u16 const soil = soil_state;
    switch (soil)
    {
        case 0:
            return gFieldPlotUntilledGroundTiles;

        case 1:
            return gFieldPlotTilledGroundTiles;

        case 2:
            return gFieldPlotWateredGroundTiles;

        case 3:
            return nullptr;

        default:
            return nullptr;
    }
}

FieldPlotRenderData const * FieldPlot::GetOverlayTiles(FieldPlot const * below, FieldPlot const * above) const
{
    FieldPlotRenderData const * variants = gFieldPlotTypeDefinitions[GetContentsType()].render_variants;
    fu8 variant_index = UINT8_MAX;

    if (static_cast<int>(contents_stage) == 0)
        return &gFieldPlotEmptyOverlayTiles;

    if (static_cast<int>(contents_stage) == 1)
        return &gFieldPlotSeededOverlayTiles;

    if (GetContentsType() != 0x14)
    {
        switch (static_cast<int>(contents_stage))
        {
            case 2:
                variant_index = gFieldPlotTypeDefinitions[GetContentsType()].state_2_variant_index;
                break;

            case 3:
                variant_index = gFieldPlotTypeDefinitions[GetContentsType()].state_3_variant_index;
                break;

            case 4:
                variant_index = gFieldPlotTypeDefinitions[GetContentsType()].state_4_variant_index;
                break;

            case 5:
                variant_index = gFieldPlotTypeDefinitions[GetContentsType()].state_5_variant_index;
                break;

            case 6:
                variant_index = gFieldPlotTypeDefinitions[GetContentsType()].state_6_variant_index;
                break;

            case 8:
                if (GetSoilState() != 3)
                    variant_index = 0;
                else
                    variant_index = 1;

                break;
        }
    }
    else if (static_cast<int>(contents_stage) == 0x07)
    {
        variant_index = 0x0C;
    }
    else
    {
        switch (static_cast<int>(contents_stage))
        {
            case 0x03:
                variant_index = 0;
                break;

            case 0x04:
                variant_index = 4;
                break;

            case 0x05:
                variant_index = 8;
                break;
        }

        if ((below == nullptr || below->GetContentsType() != 0x14 || static_cast<int>(below->contents_stage) == 7 || static_cast<int>(below->contents_stage) < static_cast<int>(contents_stage)))
        {
            if (!(above == nullptr || above->GetContentsType() != 0x14 || static_cast<int>(above->contents_stage) == 7 || static_cast<int>(above->contents_stage) < static_cast<int>(contents_stage)))
            {
                variant_index = variant_index + 1;
            }
        }
        else
        {
            if (above == nullptr || above->GetContentsType() != 0x14 || static_cast<int>(above->contents_stage) == 7 || static_cast<int>(above->contents_stage) < static_cast<int>(contents_stage))
            {
                variant_index = variant_index + 2;
            }
            else
            {
                variant_index = variant_index + 3;
            }
        }
    }

    return variants + variant_index;
}
