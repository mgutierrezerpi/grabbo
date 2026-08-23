#pragma once

#include "analysis/domain/track_dna.hpp"
#include "samples/domain/audio_sample.hpp"
#include "shared/domain/result.hpp"
#include "tracks/domain/track.hpp"

namespace musicdna {

std::string format_json(const Track& track, const AudioSample& sample, const TrackDNA& dna);
std::string format_error_json(const Error& error);

}  // namespace musicdna
