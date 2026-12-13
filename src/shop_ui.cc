#include "shop_ui.hh"
#include "ui_state.hh"

void SetShopMessageText(ShopScreenCore * core, char const * text)
{
    UiStateOwner & ui = core->dialog;

    SetUiStateLowFlags(ui, UI_SOUND_TEXT);
    SetUiStateLowFlags(ui, UI_SOUND_WAIT);
    SetUiStateLowFlags(ui, UI_SOUND_OPEN);
    SetUiStateLowFlags(ui, UI_SOUND_BIT_1);
    SetUiStateLowFlags(ui, UI_SOUND_MOVE_CHOICE);
    SetUiStateLowFlags(ui, UI_SOUND_CONFIRM_CHOICE);

    SetUiWindowText(&ui, text);
}

void SetShopDescriptionText(ShopScreenCore * core, char const * text)
{
    UiStateOwner & ui = core->dialog;
    ClearUiStateLowFlags(ui, UI_SOUND_TEXT);
    ClearUiStateLowFlags(ui, UI_SOUND_WAIT);
    ClearUiStateLowFlags(ui, UI_SOUND_OPEN);
    ClearUiStateLowFlags(ui, UI_SOUND_BIT_1);
    ClearUiStateLowFlags(ui, UI_SOUND_MOVE_CHOICE);
    ClearUiStateLowFlags(ui, UI_SOUND_CONFIRM_CHOICE);
    SetUiWindowTextAtSpeedWithVariables(&ui,
        text, 0, nullptr);
}

u8 IsShopCancelReady(ShopScreenCore const * core)
{
    return core->cancel_ready;
}

u8 IsShopConfirmReady(ShopScreenCore const * core)
{
    return core->confirm_ready;
}

void SetVCountCompareRegister(void * receiver, u16 line)
{
    REG_DISPSTAT = REG_DISPSTAT & 0xFF;
    REG_DISPSTAT = REG_DISPSTAT | (line << 8);
}
