// This file is part of the ACTS project.
//
// Copyright (C) 2016 CERN for the benefit of the ACTS project
//
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include "ActsExamples/Traccc/TracccTruthFitAlgorithm.hpp"

#include <cstddef>
#include <stdexcept>
#include <utility>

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

  m_inputParticles.initialize(m_cfg.inputParticles);
  m_inputParticleMeasurementsMap.initialize(m_cfg.inputParticleMeasurementsMap);
  m_inputMeasurements.initialize(m_cfg.inputMeasurements);
  m_inputSimHits.initialize(m_cfg.inputSimHits);
  m_inputMeasurementSimHitsMap.initialize(m_cfg.inputMeasurementSimHitsMap);

  if (m_cfg.trackingGeometry == nullptr) {
    throw std::invalid_argument("Missing tracking geometry");
  }
  if (m_cfg.detrayDetector == nullptr) {
    throw std::invalid_argument("Missing detray detector");
  }

  m_surfaceIds = ActsPlugins::DetraySurfaceIdMap(*m_cfg.detrayDetector,
                                                 *m_cfg.trackingGeometry);
}

ProcessCode TracccTruthFitAlgorithm::execute(
    const AlgorithmContext& ctx) const {
  const auto& particles = m_inputParticles(ctx);
  const auto& particleMeasurementsMap = m_inputParticleMeasurementsMap(ctx);
  const auto& measurements = m_inputMeasurements(ctx);
  const auto& simHits = m_inputSimHits(ctx);
  const auto& measurementSimHitsMap = m_inputMeasurementSimHitsMap(ctx);

  ACTS_INFO(
      "Event " << ctx.eventNumber << ": " << particles.size() << " particles, "
               << measurements.size() << " measurements, " << simHits.size()
               << " sim hits, " << particleMeasurementsMap.size()
               << " particle-measurement links, "
               << measurementSimHitsMap.size() << " measurement-simhit links");

  std::size_t nFound = 0;
  for (const auto& measurement : measurements) {
    if (m_surfaceIds.toDetray(measurement.geometryId()).has_value()) {
      ++nFound;
    } else {
      ACTS_WARNING("No detray surface for ACTS surface "
                   << measurement.geometryId());
    }
  }
  ACTS_INFO("Event " << ctx.eventNumber << ": " << nFound << " of "
                     << measurements.size()
                     << " measurements are on a detray surface ("
                     << m_surfaceIds.size() << " sensors mapped)");

  return ProcessCode::SUCCESS;
}

}  // namespace ActsExamples
