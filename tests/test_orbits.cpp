// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Vallés Puig, Ramon

#include <cmath>
#include <gtest/gtest.h>
#include <siderust/siderust.hpp>
#include <sstream>
#include <type_traits>

using namespace siderust;
using namespace qtty::literals;

namespace {

constexpr double J2000 = 2451545.0;

KeplerianOrbit earth_like_keplerian() {
  return {1.0_au,    Eccentricity{0.0167}, 0.0_deg, 0.0_deg, 102.9_deg,
          100.0_deg, Time<TT, JD>(J2000)};
}

MeanMotionOrbit earth_like_mean_motion() {
  return {1.0_au,
          Eccentricity{0.0167},
          0.0_deg,
          0.0_deg,
          102.9_deg,
          AngularRate{qtty::Degree(0.9856), qtty::Day(1.0)},
          Time<TT, JD>(J2000)};
}

ConicOrbit halley_like_conic() {
  return {0.586_au, Eccentricity{0.967}, 162.3_deg, 58.4_deg, 111.3_deg,
          38.4_deg, Time<TT, JD>(J2000)};
}

ConicOrbit hyperbolic_conic() {
  return {0.255_au,  Eccentricity{1.2}, 122.7_deg,          24.6_deg,
          241.8_deg, 12.0_deg,          Time<TT, JD>(J2000)};
}

} // namespace

TEST(Orbits, KeplerianOrbitPropagatesWithKeplerHelper) {
  KeplerianOrbit orbit = earth_like_keplerian();
  auto pos = kepler_position(orbit, Time<TT, JD>(J2000));

  EXPECT_TRUE(std::isfinite(pos.x().value()));
  EXPECT_TRUE(std::isfinite(pos.y().value()));
  EXPECT_TRUE(std::isfinite(pos.z().value()));
  EXPECT_GT(pos.distance().value(), 0.9);
  EXPECT_LT(pos.distance().value(), 1.1);
}

TEST(Orbits, MeanMotionOrbitPropagates) {
  auto pos = earth_like_mean_motion().position_at(Time<TT, JD>(J2000 + 42.0));

  EXPECT_TRUE(std::isfinite(pos.x().value()));
  EXPECT_TRUE(std::isfinite(pos.y().value()));
  EXPECT_TRUE(std::isfinite(pos.z().value()));
  EXPECT_GT(pos.distance().value(), 0.9);
  EXPECT_LT(pos.distance().value(), 1.1);
}

TEST(Orbits, ConicOrbitClassifiesKinds) {
  EXPECT_EQ(halley_like_conic().kind(), ConicKind::Elliptic);
  EXPECT_EQ(hyperbolic_conic().kind(), ConicKind::Hyperbolic);
}

TEST(Orbits, ConicKindStreamsKnownAndUnknownValues) {
  const auto unknown_conic_kind =
      static_cast<ConicKind>(999); // NOLINT(clang-analyzer-optin.core.EnumCastOutOfRange)

  std::ostringstream os;
  os << ConicKind::Elliptic << ' ' << ConicKind::Hyperbolic << ' ' << unknown_conic_kind;

  const auto text = os.str();
  EXPECT_NE(text.find("Elliptic"), std::string::npos);
  EXPECT_NE(text.find("Hyperbolic"), std::string::npos);
  EXPECT_NE(text.find("Unknown"), std::string::npos);
}

TEST(Orbits, ConicOrbitHyperbolicPropagationProducesFinitePosition) {
  auto pos = hyperbolic_conic().position_at(Time<TT, JD>(J2000 + 20.0));

  EXPECT_TRUE(std::isfinite(pos.x().value()));
  EXPECT_TRUE(std::isfinite(pos.y().value()));
  EXPECT_TRUE(std::isfinite(pos.z().value()));
}

TEST(Orbits, PreparedOrbitMatchesDirectKeplerianPropagation) {
  auto orbit = earth_like_keplerian();
  PreparedOrbit prepared(orbit);
  auto jd = Time<TT, JD>(J2000 + 17.25);

  auto direct = kepler_position(orbit, jd);
  auto cached = prepared.position_at(jd);

  EXPECT_NEAR(cached.x().value(), direct.x().value(), 1e-12);
  EXPECT_NEAR(cached.y().value(), direct.y().value(), 1e-12);
  EXPECT_NEAR(cached.z().value(), direct.z().value(), 1e-12);
}

TEST(Orbits, PreparedOrbitRejectsNonEllipticElements) {
  KeplerianOrbit invalid = earth_like_keplerian();
  invalid.eccentricity = Eccentricity{1.1};

  EXPECT_THROW({ PreparedOrbit prepared(invalid); }, InvalidArgumentError);
}

TEST(Orbits, ConicOrbitRejectsParabolicPropagation) {
  ConicOrbit invalid = hyperbolic_conic();
  invalid.eccentricity = Eccentricity{1.0};

  EXPECT_THROW(invalid.position_at(Time<TT, JD>(J2000)), InvalidArgumentError);
}
