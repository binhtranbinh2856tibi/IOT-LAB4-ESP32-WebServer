#include "ex3_hum_level.h"

enum HumState
{
  HUM_UNINIT = 0,
  HUM_DRY,
  HUM_OK,
  HUM_HUMID,
  HUM_DANGER
};

static HumState currentHumState = HUM_UNINIT;
static portMUX_TYPE humMux = portMUX_INITIALIZER_UNLOCKED;

static const char *humStateToStr(HumState s)
{
  switch (s)
  {
  case HUM_DRY:
    return "dry";
  case HUM_OK:
    return "ok";
  case HUM_HUMID:
    return "humid";
  case HUM_DANGER:
    return "danger";
  default:
    return "ok";
  }
}

const char *humLevel(float h)
{
  HumState prevState;
  HumState nextState;

  portENTER_CRITICAL(&humMux);
  prevState = currentHumState;
  nextState = prevState;

  switch (prevState)
  {
  case HUM_UNINIT:
    if (h < H_DRY)
      nextState = HUM_DRY;
    else if (h >= H_DANGER)
      nextState = HUM_DANGER;
    else if (h >= H_HUMID)
      nextState = HUM_HUMID;
    else
      nextState = HUM_OK;
    break;

  case HUM_DRY:
    if (h >= H_DANGER)
      nextState = HUM_DANGER;
    else if (h >= H_HUMID)
      nextState = HUM_HUMID;
    else if (h >= H_DRY + H_HYST)
      nextState = HUM_OK;
    break;

  case HUM_OK:
    if (h < H_DRY)
      nextState = HUM_DRY;
    else if (h >= H_DANGER)
      nextState = HUM_DANGER;
    else if (h >= H_HUMID)
      nextState = HUM_HUMID;
    break;

  case HUM_HUMID:
    if (h >= H_DANGER)
      nextState = HUM_DANGER;
    else if (h < H_DRY)
      nextState = HUM_DRY;
    else if (h < H_HUMID - H_HYST)
      nextState = HUM_OK;
    break;

  case HUM_DANGER:
    if (h < H_DRY)
      nextState = HUM_DRY;
    else if (h < H_HUMID - H_HYST)
      nextState = HUM_OK;
    else if (h < H_DANGER - H_HYST)
      nextState = HUM_HUMID;
    break;
  }

  currentHumState = nextState;
  portEXIT_CRITICAL(&humMux);

  // Chi in 1 dong ra Serial khi muc do am thay doi
  if (prevState != HUM_UNINIT && nextState != prevState)
  {
    Serial.printf("[HUM] level %s -> %s (%.1f %%)\n",
                  humStateToStr(prevState), humStateToStr(nextState), h);
  }

  return humStateToStr(nextState);
}
