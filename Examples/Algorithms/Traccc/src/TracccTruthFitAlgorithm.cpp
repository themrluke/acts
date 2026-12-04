// This file is part of the ACTS project.
//
// Copyright (C) 2016 CERN for the benefit of the ACTS project
//
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#include "ActsExamples/Traccc/TracccTruthFitAlgorithm.hpp"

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

  return ProcessCode::SUCCESS;
}

}  // namespace ActsExamples
