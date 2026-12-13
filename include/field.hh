#ifndef FIELD_HH
#define FIELD_HH

#include "prelude.h"

#include "rucksack_item.hh" // note: fwdable
#include "unknown_types.hh"

#include <stdlib.h> // rand

// Two tiles per row: upper overlay, plot top, and plot bottom.
struct FieldPlotRenderData
{
    u16 tiles[3][2];
};


struct FieldPlot
{
    FieldPlot();
    FieldPlot(u32 soil, u32 type, u32 stage);

    int GetSoilState() const { return soil_state; }

    int GetContentsType() const { return contents_type; }

    u8 GetContentsStage() const { return contents_stage; }

    u32 GetInitialObstacleDurability() const;
    bool IsTerrainBlocking() const;
    MaryScriptId GetInteractionScriptId() const;
    void SetSoilState(int soil);
    void SetContents(int type, int stage);
    u32 TillSoil(bool sunny);
    u32 HitWithHammer(int power);
    u32 HitWithAxe(int power);
    u32 CutWithSickle();
    u32 WaterSoil();
    void PlantSeeds(int type);
    RucksackItem PickUpContents();
    bool CanPlaceArticle(Article const & article) const;
    void PlaceArticle(Article const & article);
    bool HasLargeObstacle() const;

    void DayUpdate(int weather, GameDate const & date);
    void OnSeasonChange(Season season);
    u16 const * GetGroundTiles() const;
    FieldPlotRenderData const * GetOverlayTiles(FieldPlot const * below, FieldPlot const * above) const;

    /* bit 00 */ u32 soil_state : 2;
    /* bit 02 */ u32 contents_type : 6;
    /* bit 08 */ u32 contents_stage : 4;
    /* bit 0C */ u16 growth_days : 5;
    /* bit 11 */ u16 obstacle_durability : 3;
};

template <u32 Width, u32 Height>
struct Field
{
    FieldPlot const & PlotAt(int x, int y) const { return plots[x + y * Width]; }

    FieldPlot & PlotAt(int x, int y) { return plots[x + y * Width]; }

    bool Contains(i32 x, i32 y) const
    {
        bool inside = false;
        if (x >= 0 && y >= 0 && x < static_cast<i32>(Width) && y < static_cast<i32>(Height))
            inside = true;
        return inside;
    }

    FieldPlot const * TryPlotAt(i32 x, i32 y) const
    {
        FieldPlot const * plot;
        if (Contains(x, y))
            plot = &PlotAt(x, y);
        else
            plot = nullptr;
        return plot;
    }

    FieldPlotRenderData const * PlotRenderDataAt(i32 x, i32 y) const
    {
        FieldPlot const & plot = PlotAt(x, y);
        FieldPlot const * below = TryPlotAt(x, y + 1);
        FieldPlot const * above = TryPlotAt(x, y - 1);
        return plot.GetOverlayTiles(below, above);
    }

    bool FindRandomDebrisSpot(int id, i32 (&out_pos)[2]) const
    {
        bool big = id > 0x1A;

        for (u32 i = 0; i < 100; i++)
        {
            int x, y;

            if (big)
            {
                x = rand() % (Width - 1);
                y = rand() % (Height - 1);
            }
            else
            {
                x = rand() % Width;
                y = rand() % Height;
            }

            if (PlotAt(x, y).HasLargeObstacle())
                continue;

            if (big)
            {
                if (PlotAt(x + 1, y + 0).HasLargeObstacle())
                    continue;

                if (PlotAt(x + 0, y + 1).HasLargeObstacle())
                    continue;

                if (PlotAt(x + 1, y + 1).HasLargeObstacle())
                    continue;
            }

            out_pos[0] = x;
            out_pos[1] = y;

            return true;
        }

        return false;
    }

    void ScatterDebris(int id)
    {
        i32 pos[2];

        if (FindRandomDebrisSpot(id, pos))
        {
            bool big = id > 0x1A;

            PlotAt(pos[0] + 0, pos[1] + 0).SetContents(id + 0, 8);

            if (big)
            {
                PlotAt(pos[0] + 1, pos[1] + 0).SetContents(id + 1, 8);
                PlotAt(pos[0] + 0, pos[1] + 1).SetContents(id + 2, 8);
                PlotAt(pos[0] + 1, pos[1] + 1).SetContents(id + 3, 8);
            }
        }
    }

    static int ChooseStormDebrisType()
    {
        if ((rand() & 1) != 0)
            return 0x1F;

        return 0x23;
    }

    void DayUpdate(int weather, GameDate const & date)
    {
        for (FieldPlot * it = plots; it < plots + Width * Height; it++)
        {
            it->DayUpdate(weather, date);
        }

        if (weather == WEATHER_TYPHOON || weather == WEATHER_SNOWSTORM)
        {
            int id;

            id = ChooseStormDebrisType();
            ScatterDebris(id);

            id = ChooseStormDebrisType();
            ScatterDebris(id);
        }
    }

    /* +0000 */ FieldPlot plots[Height * Width];
};

#endif // FIELD_HH
