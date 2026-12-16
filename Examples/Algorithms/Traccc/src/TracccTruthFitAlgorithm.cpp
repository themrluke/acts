// This file is part of the ACTS project.
//
// Copyright (C) 2016 CERN for the benefit of the ACTS project
//
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include "ActsExamples/Traccc/TracccTruthFitAlgorithm.hpp"

#include "Acts/Definitions/TrackParametrization.hpp"
#include "Acts/Definitions/Units.hpp"
#include "Acts/EventData/TransformationHelpers.hpp"
#include "Acts/Seeding/EstimateTrackParamsFromSeed.hpp"
#include "Acts/Surfaces/Surface.hpp"
#include "ActsExamples/EventData/Index.hpp"
#include "ActsExamples/Utilities/Range.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

namespace ActsExamples {

TracccTruthFitAlgorithm::TracccTruthFitAlgorithm(
    const Config& config, std::unique_ptr<const Acts::Logger> logger)
    : IAlgorithm("TracccTruthFitAlgorithm", std::move(logger)), m_cfg(config) {
  if (m_cfg.inputParticles.empty()) {
    throw std::invalid_argument("Missing input particles");
  }
  if (m_cfg.inputParticleMeasurementsMap.empty()) {
    throw std::invalid_argument("Missing input particle-measurements map");
  }
  if (m_cfg.inputMeasurements.empty()) {
    throw std::invalid_argument("Missing input measurements");
  }
  if (m_cfg.inputSimHits.empty()) {
    throw std::invalid_argument("Missing input sim hits");
  }
  if (m_cfg.inputMeasurementSimHitsMap.empty()) {
    throw std::invalid_argument("Missing input measurement-simhits map");
  }
  if (m_cfg.inputTracccMeasurements.empty()) {
    throw std::invalid_argument("Missing input traccc measurements");
  }
  if (m_cfg.trackingGeometry == nullptr) {
    throw std::invalid_argument("Missing tracking geometry");
  }
  if (m_cfg.outputTracks.empty()) {
    throw std::invalid_argument("Missing output tracks");
  }

  m_inputParticles.initialize(m_cfg.inputParticles);
  m_inputParticleMeasurementsMap.initialize(m_cfg.inputParticleMeasurementsMap);
  m_inputMeasurements.initialize(m_cfg.inputMeasurements);
  m_inputSimHits.initialize(m_cfg.inputSimHits);
  m_inputMeasurementSimHitsMap.initialize(m_cfg.inputMeasurementSimHitsMap);
  m_inputTracccMeasurements.initialize(m_cfg.inputTracccMeasurements);
  m_outputTracks.initialize(m_cfg.outputTracks);
}

ProcessCode TracccTruthFitAlgorithm::execute(
    const AlgorithmContext& ctx) const {
  const auto& particles = m_inputParticles(ctx);
  const auto& particleMeasurementsMap = m_inputParticleMeasurementsMap(ctx);
  const auto& measurements = m_inputMeasurements(ctx);
  const auto& simHits = m_inputSimHits(ctx);
  const auto& measurementSimHitsMap = m_inputMeasurementSimHitsMap(ctx);
  const auto& tracccMeasurements = m_inputTracccMeasurements(ctx);

  ACTS_INFO(
      "Event " << ctx.eventNumber << ": " << particles.size() << " particles, "
               << measurements.size() << " measurements, " << simHits.size()
               << " sim hits, " << particleMeasurementsMap.size()
               << " particle-measurement links, "
               << measurementSimHitsMap.size() << " measurement-simhit links");

  std::size_t n2D = 0;
  std::size_t nBadLink = 0;
  for (std::size_t i = 0; i < tracccMeasurements.size(); ++i) {
    const auto tracccMeasurement = tracccMeasurements.at(i);
    if (tracccMeasurement.dimensions() == 2u) {
      ++n2D;
    }
    if (tracccMeasurement.identifier() >= measurements.size()) {
      ++nBadLink;
    }
  }
  ACTS_INFO("Event " << ctx.eventNumber << ": " << tracccMeasurements.size()
                     << " of " << measurements.size()
                     << " measurements converted to traccc. " << n2D
                     << "x 2D and " << nBadLink << " with a bad link to ACTS");

  std::unordered_map<Index, unsigned int> tracccPositions;
  for (std::size_t i = 0; i < tracccMeasurements.size(); ++i) {
    tracccPositions.emplace(tracccMeasurements.at(i).identifier(), i);
  }

  // The starting uncertainties, in the form the ACTS helper wants them
  Acts::EstimateTrackParamCovarianceConfig covarianceConfig;
  covarianceConfig.initialSigmaQoverPt = m_cfg.initialSigmaQoverPt;
  covarianceConfig.initialSigmaPtRel = m_cfg.initialSigmaPtRel;
  for (std::size_t i = 0; i < Acts::eBoundSize; ++i) {
    covarianceConfig.initialSigmas[i] = m_cfg.initialSigmas[i];
    covarianceConfig.initialVarInflation[i] = m_cfg.initialVarInflation[i];
  }

  TracccHostTracks tracks{m_memory, vecmem::get_data(tracccMeasurements)};

  for (const auto& particle : particles) {
    // (hit time, ACTS index) of each of this particle's measurements
    std::vector<std::pair<double, Index>> timedMeasurements;
    const auto links =
        makeRange(particleMeasurementsMap.equal_range(particle.particleId()));
    for (const auto& [barcode, measurementIndex] : links) {
      const auto simHitLink = measurementSimHitsMap.find(measurementIndex);
      if (simHitLink == measurementSimHitsMap.end()) {
        ACTS_WARNING("No sim hit for measurement " << measurementIndex);
        continue;
      }
      const auto& simHit = *simHits.nth(simHitLink->second);
      timedMeasurements.emplace_back(simHit.time(), measurementIndex);
    }

    if (timedMeasurements.empty()) {
      ACTS_WARNING("No timed measurements for particle "
                   << particle.particleId());
      continue;
    }

    const bool needsSorting = !std::ranges::is_sorted(timedMeasurements);
    std::ranges::sort(timedMeasurements);
    ACTS_INFO(
        "Event " << ctx.eventNumber << ": particle " << particle.particleId()
                 << " has " << timedMeasurements.size()
                 << " measurements, from "
                 << timedMeasurements.front().first / Acts::UnitConstants::ns
                 << " ns to "
                 << timedMeasurements.back().first / Acts::UnitConstants::ns
                 << " ns, needed sorting: " << (needsSorting ? "yes" : "no"));

    std::vector<unsigned int> trackPositions;
    for (const auto& [time, measurementIndex] : timedMeasurements) {
      const auto entry = tracccPositions.find(measurementIndex);
      if (entry == tracccPositions.end()) {
        ACTS_WARNING("No traccc measurement for ACTS measurement "
                     << measurementIndex);
        continue;
      }
      trackPositions.push_back(entry->second);
    }
    if (trackPositions.empty()) {
      ACTS_WARNING("No traccc measurements for particle "
                   << particle.particleId());
      continue;
    }

    const auto firstMeasurement = tracccMeasurements.at(trackPositions.front());
    const auto& firstHit = *simHits.nth(
        measurementSimHitsMap.find(firstMeasurement.identifier())->second);
    const Acts::Surface* surface =
        m_cfg.trackingGeometry->findSurface(firstHit.geometryId());
    if (surface == nullptr) {
      ACTS_WARNING("No surface " << firstHit.geometryId());
      continue;
    }

    const double momentum =
        firstHit.momentum4Before().segment<3>(Acts::eMom0).norm();
    const auto startResult = Acts::transformFreeToBoundParameters(
        firstHit.position(), firstHit.time(), firstHit.directionBefore(),
        particle.charge() / momentum, *surface, ctx.recoGeoContext);
    if (!startResult.ok()) {
      ACTS_WARNING("No starting parameters for particle "
                   << particle.particleId());
      continue;
    }
    const Acts::BoundVector& start = *startResult;

    const Acts::BoundMatrix covariance =
        Acts::estimateTrackParamCovariance(covarianceConfig, start, false);

    traccc::bound_track_parameters<> tracccStart;
    tracccStart.set_surface_link(firstMeasurement.surface_link());
    tracccStart.set_bound_local({
        static_cast<float>(start[Acts::eBoundLoc0]),
        static_cast<float>(start[Acts::eBoundLoc1]),
    });
    tracccStart.set_phi(static_cast<float>(start[Acts::eBoundDir0]));
    tracccStart.set_theta(static_cast<float>(start[Acts::eBoundDir1]));
    tracccStart.set_qop(static_cast<float>(start[Acts::eBoundQOverP]));
    tracccStart.set_time(static_cast<float>(start[Acts::eBoundTime]));

    for (unsigned int i = 0; i < Acts::eBoundSize; ++i) {
      detray::getter::element(tracccStart.covariance(), i, i) =
          static_cast<float>(covariance(i, i));
    }

    decltype(tracks.tracks)::object_type track;
    track.params() = tracccStart;

    for (const unsigned int position : trackPositions) {
      track.constituent_links().push_back(
          {traccc::edm::track_constituent_link::measurement, position});
    }

    tracks.tracks.push_back(track);

    ACTS_INFO("Event "
              << ctx.eventNumber << ": track with " << trackPositions.size()
              << " measurements, momentum "
              << momentum / Acts::UnitConstants::GeV << " GeV, starts at loc0 "
              << tracccStart.bound_local()[0] << " mm (measured "
              << firstMeasurement.local_position()[0] << " mm), q/p sigma "
              << std::sqrt(covariance(Acts::eBoundQOverP, Acts::eBoundQOverP))
              << " / GeV");
  }

  ACTS_INFO("Event " << ctx.eventNumber << ": built " << tracks.tracks.size()
                     << " traccc tracks from " << particles.size()
                     << " particles");

  m_outputTracks(ctx, std::move(tracks));

  return ProcessCode::SUCCESS;
}

}  // namespace ActsExamples
