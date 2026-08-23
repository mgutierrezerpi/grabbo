#pragma once

#include "analysis/track_dna.hpp"
#include "common/result.hpp"
#include "samples/audio_sample.hpp"
#include "tracks/track.hpp"

namespace musicdna {

std::string format_json(const Track& track, const AudioSample& sample, const TrackDNA& dna);
std::string format_error_json(const Error& error);

}  // namespace musicdna
