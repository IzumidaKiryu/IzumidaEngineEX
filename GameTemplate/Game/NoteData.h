//NoteData.hのプログラム
#pragma once
#include "string"
struct NoteData {
    float time;   // 出現タイミング（秒）
    int lane;     // レーン番号
    std::string type;
    float duration; // 長押しノーツ用。
};

//class NoteData:public IGameObject
//{
//	
//};

