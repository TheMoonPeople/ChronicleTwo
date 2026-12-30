#pragma once

class CBattleCharaInfo;

namespace heroes {

/**
 * Reports whether a hero has no health left and no module helps them up.
 */
bool Falls(CBattleCharaInfo &battle);

} // namespace heroes
