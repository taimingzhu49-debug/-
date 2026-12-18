#pragma once

#include "Room.h"
#include <algorithm>
#include <string>

namespace room3d {
struct Chapter {
    const char* name;
    const char* device;
    const char* mission;
    const char* tip;
    const char* outcome;
};

inline constexpr std::array<Chapter,6> chapters{{
    {u8"初光",u8"单镜反射",u8"依次照亮 A 和 B，恢复站内照明。",
     u8"先向左轻拖镜子，再向右扫过 B。",u8"照明恢复，通往上层的线路已接通。"},
    {u8"越界",u8"空间中继",u8"让光绕过隔墙，再依次点亮两座塔。",
     u8"先让 M1 照到 M2，再转动 M2。",u8"中继塔上线，观测站收到第一条信号。"},
    {u8"潮汐",u8"棱镜折射",u8"旋转棱镜，依次唤醒两侧的信标。",
     u8"左右拖动棱镜，观察出射光的弧线。",u8"两座信标开始同步，校准通道已开启。"},
    {u8"狭缝",u8"双路联锁",u8"让金光穿过墙孔，蓝光越过隔墙。",
     u8"先移镜对准狭缝，再转棱镜接通 B。",u8"两路供电同步，光谱分析仪已就绪。"},
    {u8"虹迹",u8"色散与滤光",u8"分解白光，让红光和蓝光各归其位。",
     u8"交换滤片，使 A 接收红光，B 接收蓝光。",u8"光谱校验完成，核心舱解除封锁。"},
    {u8"复明",u8"分束与联动",u8"用一束光同时为两座主塔供能。",
     u8"先调分束镜，再单独微调右侧反射镜。",u8"主塔重新点亮，观测站向夜空发出信号。"}
}};

inline std::string clockText(int seconds) {
    return (seconds < 600 ? "0" : "") + std::to_string(seconds / 60) +
           (seconds % 60 < 10 ? ":0" : ":") + std::to_string(seconds % 60);
}

struct Progress {
    std::array<int, campaign.size()> best{};
    int current = 0;
    bool sound = true;
    int completed() const {
        return static_cast<int>(std::count_if(best.begin(), best.end(), [](int t){return t > 0;}));
    }
    int next(int stage) const {
        for (int offset = 1; offset <= int(campaign.size()); ++offset) {
            const int candidate = (stage+offset)%int(campaign.size());
            if (!best[candidate]) return candidate;
        }
        return (stage+1)%int(campaign.size());
    }
};

struct Session {
    Progress progress;
    int selected = 0;
    bool hints = false;
    bool assisted = false;
    bool finished = false;
    bool reviewing = false;
    bool inProgress = false;
    float elapsed = 0;
    float stable = 0;
    int stage() const { return progress.current; }
    int seconds() const { return std::max(1,int(std::ceil(elapsed))); }
    void start(int index) {
        progress.current = index;
        selected = 0;
        hints = assisted = finished = reviewing = false;
        inProgress = true;
        elapsed = stable = 0;
    }
    void assist(Room& room) {
        if (!hints || finished || room.progress()==2) return;
        if (room.spectrum() && room.filtersSwapped) {
            room.filtersSwapped=false;
        } else {
            room.align(selected);
            if (room.opticCount()==2 && selected==0) selected=1;
        }
        assisted=true;
    }
    bool advance(const Room& room, float dt) {
        if (finished) return false;
        if (!reviewing) elapsed += dt;
        if (room.progress() < 2) {
            stable = 0;
            reviewing = false;
        } else if (!reviewing) {
            stable += dt;
            if (stable >= .78f) {
                finished = true;
                int& best = progress.best[stage()];
                if (!best || seconds() < best) best = seconds();
                return true;
            }
        }
        return false;
    }
};
}
