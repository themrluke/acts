// This file is part of the ACTS project.
//
// Copyright (C) 2016 CERN for the benefit of the ACTS project
//
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.

#pragma once

#include "Acts/Geometry/TrackingGeometry.hpp"
#include "Acts/Utilities/Logger.hpp"
#include "ActsExamples/EventData/Measurement.hpp"
#include "ActsExamples/EventData/SimHit.hpp"
#include "ActsExamples/EventData/SimParticle.hpp"
#include "ActsExamples/EventData/TruthMatching.hpp"
#include "ActsExamples/Framework/DataHandle.hpp"
#include "ActsExamples/Framework/IAlgorithm.hpp"
#include "ActsExamples/Framework/ProcessCode.hpp"
#include "ActsPlugins/Detray/DetraySurfaceIdMap.hpp"

#include <memory>
#include <string>

#include <detray/core/detector.hpp>
#include <detray/detectors/odd_metadata.hpp>

namespace ActsExamples {

/// Build traccc track candidates from ACTS truth and fit them with traccc
class TracccTruthFitAlgorithm final : public IAlgorithm {
 public:
  /// The detray detector type for the ODD
  using DetrayDetector =
      detray::host::detector<detray::odd_metadata<detray::array<float>>>;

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
    /// The ACTS tracking geometry
    std::shared_ptr<const Acts::TrackingGeometry> trackingGeometry;
    /// The same geometry, converted to detray
    std::shared_ptr<const DetrayDetector> detrayDetector;
  };

  explicit TracccTruthFitAlgorithm(
      const Config& config,
      std::unique_ptr<const Acts::Logger> logger = nullptr);

  ProcessCode execute(const AlgorithmContext& ctx) const final;

  const Config& config() const { return m_cfg; }

 private:
  Config m_cfg;

  /// ACTS sensor id <-> detray sensor id, built in the constructor
  ActsPlugins::DetraySurfaceIdMap m_surfaceIds;

  ReadDataHandle<SimParticleContainer> m_inputParticles{this, "InputParticles"};
  ReadDataHandle<ParticleMeasurementsMap> m_inputParticleMeasurementsMap{
      this, "InputParticleMeasurementsMap"};

  ReadDataHandle<MeasurementContainer> m_inputMeasurements{this,
                                                           "InputMeasurements"};
  ReadDataHandle<SimHitContainer> m_inputSimHits{this, "InputSimHits"};
  ReadDataHandle<MeasurementSimHitsMap> m_inputMeasurementSimHitsMap{
      this, "InputMeasurementSimHitsMap"};
};

}  // namespace ActsExamples
