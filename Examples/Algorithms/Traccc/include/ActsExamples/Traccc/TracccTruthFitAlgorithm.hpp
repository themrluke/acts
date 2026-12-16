// This file is part of the ACTS project.
//
// Copyright (C) 2016 CERN for the benefit of the ACTS project
//
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include "Acts/Definitions/Units.hpp"
#include "Acts/Geometry/TrackingGeometry.hpp"
#include "Acts/Utilities/Logger.hpp"
#include "ActsExamples/EventData/Measurement.hpp"
#include "ActsExamples/EventData/SimHit.hpp"
#include "ActsExamples/EventData/SimParticle.hpp"
#include "ActsExamples/EventData/TruthMatching.hpp"
#include "ActsExamples/Framework/DataHandle.hpp"
#include "ActsExamples/Framework/IAlgorithm.hpp"
#include "ActsExamples/Framework/ProcessCode.hpp"
#include "ActsExamples/Traccc/TracccEventData.hpp"

#include <array>
#include <memory>
#include <string>

#include <vecmem/memory/host_memory_resource.hpp>

namespace ActsExamples {

/// Build traccc track candidates from ACTS truth and fit them with traccc
class TracccTruthFitAlgorithm final : public IAlgorithm {
 public:
  struct Config {
    /// Truth particles to fit (after particle selection)
    std::string inputParticles;
    /// Which measurements each particle made
    std::string inputParticleMeasurementsMap;
    /// All measurements in the event
    std::string inputMeasurements;
    /// All simulated hits in the event
    std::string inputSimHits;
    /// Which simulated hit each measurement came from
    std::string inputMeasurementSimHitsMap;
    /// The same measurements, converted to traccc by ActsMeasToTracccAlg
    std::string inputTracccMeasurements;
    /// The ACTS tracking geometry, to find the surface each track starts on
    std::shared_ptr<const Acts::TrackingGeometry> trackingGeometry;
    /// Starting uncertainties (loc0, loc1, phi, theta, q/p, time)
    std::array<double, 6> initialSigmas = {
        1 * Acts::UnitConstants::mm,     1 * Acts::UnitConstants::mm,
        1 * Acts::UnitConstants::degree, 1 * Acts::UnitConstants::degree,
        0 / Acts::UnitConstants::GeV,    1 * Acts::UnitConstants::ns};
    /// Starting uncertainty on q/pt, added to the one on q/p
    double initialSigmaQoverPt = 0.1 / Acts::UnitConstants::GeV;
    /// Relative starting uncertainty on pt, added to the one on q/p
    double initialSigmaPtRel = 0.1;
    /// Factors to multiply the starting variances with
    std::array<double, 6> initialVarInflation = {1, 1, 1, 1, 1, 1};
    /// The traccc tracks built from truth, one per particle, ready to be fitted
    std::string outputTracks;
  };

  explicit TracccTruthFitAlgorithm(
      const Config& config,
      std::unique_ptr<const Acts::Logger> logger = nullptr);

  ProcessCode execute(const AlgorithmContext& ctx) const final;

  const Config& config() const { return m_cfg; }

 private:
  Config m_cfg;

  /// Where the memory for the output tracks comes from
  mutable vecmem::host_memory_resource m_memory;

  ReadDataHandle<SimParticleContainer> m_inputParticles{this, "InputParticles"};
  ReadDataHandle<ParticleMeasurementsMap> m_inputParticleMeasurementsMap{
      this, "InputParticleMeasurementsMap"};

  ReadDataHandle<MeasurementContainer> m_inputMeasurements{this,
                                                           "InputMeasurements"};
  ReadDataHandle<SimHitContainer> m_inputSimHits{this, "InputSimHits"};
  ReadDataHandle<MeasurementSimHitsMap> m_inputMeasurementSimHitsMap{
      this, "InputMeasurementSimHitsMap"};

  ReadDataHandle<TracccHostMeasurements> m_inputTracccMeasurements{
      this, "InputTracccMeasurements"};

  WriteDataHandle<TracccHostTracks> m_outputTracks{this, "OutputTracks"};
};

}  // namespace ActsExamples
