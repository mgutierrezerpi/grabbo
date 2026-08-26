#pragma once

#include "spotify/domain/listening_history_provider.hpp"
#include "taste_profile/domain/taste_profile.hpp"

namespace musicdna {

class BuildTasteProfile {
   public:
    Result<TasteProfile> run(ListeningHistoryProvider& provider) const;
};

}  // namespace musicdna
