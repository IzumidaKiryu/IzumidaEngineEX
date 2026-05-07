#pragma once
#include "NoteData.h"

struct ChartData {
    std::string songName;
    int bpm;
    float offset;
    std::vector<NoteData> notes;
};
//class ChartData:public IGameObject
//{
//};

