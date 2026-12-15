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
  if (m_cfg.inputTracccMeasurements.empty()) {
    throw std::invalid_argument("Missing input traccc measurements");
  }

  m_inputParticles.initialize(m_cfg.inputParticles);
  m_inputParticleMeasurementsMap.initialize(m_cfg.inputParticleMeasurementsMap);
  m_inputMeasurements.initialize(m_cfg.inputMeasurements);
  m_inputSimHits.initialize(m_cfg.inputSimHits);
  m_inputMeasurementSimHitsMap.initialize(m_cfg.inputMeasurementSimHitsMap);
  m_inputTracccMeasurements.initialize(m_cfg.inputTracccMeasurements);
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

  return ProcessCode::SUCCESS;
}

}  // namespace ActsExamples
