// src/scene/ion_species.cpp
// 第 25 天：离子外观的取数逻辑。

#include "scene/ion_species.h"

#include <algorithm>

namespace scene
{

IonSpecies makeIonSpecies(const chemistry::ElementMeta& element, int charge)
{
    IonSpecies species;
    species.symbol = element.symbol;
    species.charge = charge;

    // ---------- 半径 ----------
    for (const chemistry::IonInfo& info : element.commonIons)
    {
        if (info.charge == charge && info.radiusPm > 0.0)
        {
            species.radiusPm      = static_cast<float>(info.radiusPm);
            species.radiusFromTable = true;
            break;
        }
    }

    // ---------- 颜色 ----------
    // 基色用 CPK（和周期表、分子里的原子一致），再按电荷做一点点区分：
    //   阳离子提亮 —— 变小、变「热」，和阴离子放在一起时不会糊成一片；
    //   阴离子稍微压暗 —— 大球更沉，眼睛会先看到小的那些（这正是要看的对比）。
    glm::vec3 base(element.cpkColor[0], element.cpkColor[1], element.cpkColor[2]);
    if (charge > 0)
        species.color = glm::mix(base, glm::vec3(1.0f), 0.22f);
    else if (charge < 0)
        species.color = base * 0.88f;
    else
        species.color = base;

    return species;
}

} // namespace scene
