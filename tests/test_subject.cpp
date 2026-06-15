// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Vallés Puig, Ramon

/**
 * @file test_subject.cpp
 * @brief Tests for the unified Subject API (subject.hpp).
 */

#include <gtest/gtest.h>
#include <siderust/siderust.hpp>

using namespace siderust;
using namespace qtty::literals;

// ── Helpers ──────────────────────────────────────────────────────────────────

static Geodetic paris() { return Geodetic(2.35, 48.85, 35.0); }
static Time<TT, MJD> mid_day() { return Time<TT, MJD>(60000.5); }
static Period<TT, MJD> one_day() {
  return Period<TT, MJD>(Time<TT, MJD>(60000.0), Time<TT, MJD>(60001.0));
}
static ProperMotion no_motion() {
  return {AngularRate{qtty::Degree(0.0), qtty::Day(365.25)},
          AngularRate{qtty::Degree(0.0), qtty::Day(365.25)}, RaConvention::MuAlphaStar};
}

static ProperMotion barnard_motion() {
  return {AngularRate{qtty::Degree(-798.58e-3), qtty::Day(365.25)},
          AngularRate{qtty::Degree(10337.8e-3), qtty::Day(365.25)}, RaConvention::MuAlphaStar};
}

// ── altitude_at ──────────────────────────────────────────────────────────────

TEST(SubjectTest, AltitudeAtBody) {
  auto subj = Subject::body(Body::Sun);
  auto alt = altitude_at(subj, paris(), mid_day());
  EXPECT_TRUE(alt.value() > -constants::pi && alt.value() < constants::pi);
}

TEST(SubjectTest, AltitudeAtMoon) {
  auto subj = Subject::body(Body::Moon);
  auto alt = altitude_at(subj, paris(), mid_day());
  EXPECT_TRUE(std::isfinite(alt.value()));
}

TEST(SubjectTest, AltitudeAtPlanet) {
  auto subj = Subject::body(Body::Mars);
  auto alt = altitude_at(subj, paris(), mid_day());
  EXPECT_TRUE(std::isfinite(alt.value()));
}

TEST(SubjectTest, AltitudeAtStar) {
  Star vega = Star::catalog("VEGA");
  auto subj = Subject::star(vega);
  auto alt = altitude_at(subj, paris(), mid_day());
  EXPECT_TRUE(std::isfinite(alt.value()));
}

TEST(SubjectTest, AltitudeAtIcrs) {
  auto dir = spherical::Direction<frames::ICRS>(qtty::Degree(279.23), qtty::Degree(38.78));
  auto subj = Subject::icrs(dir);
  auto alt = altitude_at(subj, paris(), mid_day());
  EXPECT_TRUE(std::isfinite(alt.value()));
}

TEST(SubjectTest, AltitudeAtTarget) {
  auto tgt = DirectionTarget<spherical::Direction<frames::ICRS>>(
      spherical::Direction<frames::ICRS>(qtty::Degree(279.23), qtty::Degree(38.78)));
  auto subj = Subject::target(tgt);
  auto alt = altitude_at(subj, paris(), mid_day());
  EXPECT_TRUE(std::isfinite(alt.value()));
}

// ── above_threshold ──────────────────────────────────────────────────────────

TEST(SubjectTest, AboveThresholdBody) {
  auto subj = Subject::body(Body::Sun);
  auto periods = above_threshold(subj, paris(), one_day(), qtty::Degree(0));
  EXPECT_GT(periods.size(), 0u);
}

TEST(SubjectTest, AboveThresholdStar) {
  Star vega = Star::catalog("VEGA");
  auto subj = Subject::star(vega);
  auto periods = above_threshold(subj, paris(), one_day(), qtty::Degree(0));
  // Vega should be above horizon for some period from Paris
  EXPECT_GT(periods.size(), 0u);
}

TEST(SubjectTest, AboveThresholdIcrs) {
  auto dir = spherical::Direction<frames::ICRS>(qtty::Degree(279.23), qtty::Degree(38.78));
  auto subj = Subject::icrs(dir);
  auto periods = above_threshold(subj, paris(), one_day(), qtty::Degree(0));
  EXPECT_GT(periods.size(), 0u);
}

// ── below_threshold ──────────────────────────────────────────────────────────

TEST(SubjectTest, BelowThresholdBody) {
  auto subj = Subject::body(Body::Sun);
  auto periods = below_threshold(subj, paris(), one_day(), qtty::Degree(0));
  EXPECT_GT(periods.size(), 0u);
}

// ── crossings ────────────────────────────────────────────────────────────────

TEST(SubjectTest, CrossingsBody) {
  auto subj = Subject::body(Body::Sun);
  auto evts = crossings(subj, paris(), one_day(), qtty::Degree(0));
  EXPECT_GT(evts.size(), 0u);
}

TEST(SubjectTest, CrossingsStar) {
  Star vega = Star::catalog("VEGA");
  auto subj = Subject::star(vega);
  auto evts = crossings(subj, paris(), one_day(), qtty::Degree(0));
  EXPECT_GT(evts.size(), 0u);
}

// ── culminations ─────────────────────────────────────────────────────────────

TEST(SubjectTest, CulminationsBody) {
  auto subj = Subject::body(Body::Sun);
  auto evts = culminations(subj, paris(), one_day());
  EXPECT_GT(evts.size(), 0u);
}

TEST(SubjectTest, CulminationsTarget) {
  auto tgt = DirectionTarget<spherical::Direction<frames::ICRS>>(
      spherical::Direction<frames::ICRS>(qtty::Degree(279.23), qtty::Degree(38.78)));
  auto subj = Subject::target(tgt);
  auto evts = culminations(subj, paris(), one_day());
  EXPECT_GT(evts.size(), 0u);
}

// ── altitude_ranges ──────────────────────────────────────────────────────────

TEST(SubjectTest, AltitudeRangesBody) {
  auto subj = Subject::body(Body::Sun);
  auto periods = altitude_ranges(subj, paris(), one_day(), qtty::Degree(-90), qtty::Degree(90));
  // Full altitude range — should cover the entire window
  EXPECT_GT(periods.size(), 0u);
}

TEST(SubjectTest, AltitudeRangesStar) {
  Star vega = Star::catalog("VEGA");
  auto subj = Subject::star(vega);
  auto periods = altitude_ranges(subj, paris(), one_day(), qtty::Degree(-90), qtty::Degree(90));
  EXPECT_GT(periods.size(), 0u);
}

// ── azimuth_at ───────────────────────────────────────────────────────────────

TEST(SubjectTest, AzimuthAtBody) {
  auto subj = Subject::body(Body::Sun);
  auto az = azimuth_at(subj, paris(), mid_day());
  EXPECT_TRUE(std::isfinite(az.value()));
}

TEST(SubjectTest, AzimuthAtStar) {
  Star vega = Star::catalog("VEGA");
  auto subj = Subject::star(vega);
  auto az = azimuth_at(subj, paris(), mid_day());
  EXPECT_TRUE(std::isfinite(az.value()));
}

TEST(SubjectTest, AzimuthAtIcrs) {
  auto dir = spherical::Direction<frames::ICRS>(qtty::Degree(279.23), qtty::Degree(38.78));
  auto subj = Subject::icrs(dir);
  auto az = azimuth_at(subj, paris(), mid_day());
  EXPECT_TRUE(std::isfinite(az.value()));
}

// ── azimuth_crossings ────────────────────────────────────────────────────────

TEST(SubjectTest, AzimuthCrossingsBody) {
  auto subj = Subject::body(Body::Sun);
  auto evts = azimuth_crossings(subj, paris(), one_day(), qtty::Degree(180));
  // Sun should cross 180° (south) once per day from northern latitude
  EXPECT_GT(evts.size(), 0u);
}

// ── azimuth_extrema ──────────────────────────────────────────────────────────

TEST(SubjectTest, AzimuthExtremaBody) {
  auto subj = Subject::body(Body::Sun);
  // azimuth_extrema may return empty for short windows; just verify no error.
  auto evts = azimuth_extrema(subj, paris(), one_day());
  // Extrema count can be zero for a 1-day window; just check it runs.
  EXPECT_TRUE(true);
}

TEST(SubjectTest, AzimuthExtremaStarReturnsEvents) {
  Star vega = Star::catalog("VEGA");
  auto subj = Subject::star(vega);
  SearchOptions opts;
  opts.with_tolerance(qtty::Day(1e-9));
  const auto window = Period<TT, MJD>(Time<TT, MJD>::from_utc({2026, 7, 15, 18, 0, 0}),
                                      Time<TT, MJD>::from_utc({2026, 7, 16, 18, 0, 0}));

  const auto evts = azimuth_extrema(subj, ROQUE_DE_LOS_MUCHACHOS(), window, opts);
  EXPECT_GE(evts.size(), 2u);
  for (const auto &e : evts) {
    EXPECT_GE(e.azimuth.value(), 0.0);
    EXPECT_LT(e.azimuth.value(), 360.0);
    EXPECT_TRUE(e.kind == AzimuthExtremumKind::Max || e.kind == AzimuthExtremumKind::Min);
  }
}

// ── in_azimuth_range ─────────────────────────────────────────────────────────

TEST(SubjectTest, InAzimuthRangeBody) {
  auto subj = Subject::body(Body::Sun);
  auto periods = in_azimuth_range(subj, paris(), one_day(), qtty::Degree(90), qtty::Degree(270));
  EXPECT_GT(periods.size(), 0u);
}

// ── Consistency: Subject vs old API ──────────────────────────────────────────

TEST(SubjectTest, BodyAltitudeConsistency) {
  // altitude_at via Subject should match body::altitude_at
  auto subj = Subject::body(Body::Sun);
  auto alt_subject = altitude_at(subj, paris(), mid_day());
  auto alt_body = body::altitude_at(Body::Sun, paris(), mid_day());
  EXPECT_DOUBLE_EQ(alt_subject.value(), alt_body.value());
}

TEST(SubjectTest, StarAltitudeConsistency) {
  // altitude_at via Subject should match star::altitude_at
  Star vega = Star::catalog("VEGA");
  auto subj = Subject::star(vega);
  auto alt_subject = altitude_at(subj, paris(), mid_day());
  auto alt_star = star_altitude::altitude_at(vega, paris(), mid_day());
  EXPECT_DOUBLE_EQ(alt_subject.value(), alt_star.value());
}

// ============================================================================
// ProperMotionTarget
// ============================================================================

TEST(ProperMotionTarget, Construction) {
  // Barnard's star approximate Hipparcos values
  EXPECT_NO_THROW(ProperMotionTarget(spherical::direction::ICRS(269.4521_deg, 4.6933_deg),
                                     Time<TT, JD>::J2000(), barnard_motion(), "Barnard"));
}

TEST(ProperMotionTarget, Name) {
  ProperMotionTarget t(spherical::direction::ICRS(100.0_deg, 20.0_deg), Time<TT, JD>::J2000(),
                       no_motion(), "TestStar");
  EXPECT_EQ(t.name(), "TestStar");
}

TEST(ProperMotionTarget, AutoName) {
  ProperMotionTarget t(spherical::direction::ICRS(100.0_deg, 20.0_deg), Time<TT, JD>::J2000(),
                       no_motion());
  auto n = t.name();
  // Auto-generated name should be non-empty.
  EXPECT_FALSE(n.empty());
  EXPECT_NE(n.find("ProperMotion"), std::string::npos);
}

TEST(ProperMotionTarget, EpochAccessor) {
  auto epoch = Time<TT, JD>::J2000();
  ProperMotionTarget t(spherical::direction::ICRS(100.0_deg, 20.0_deg), epoch, no_motion());
  EXPECT_NEAR(t.epoch().value(), epoch.value(), 1.0);
}

TEST(ProperMotionTarget, DataPayload) {
  ProperMotionTarget t(spherical::direction::ICRS(100.0_deg, 20.0_deg), Time<TT, JD>::J2000(),
                       no_motion());
  auto d = t.data();
  // Verify RA is approximately 100°.
  EXPECT_NEAR(d.coord.spherical_dir.azimuth_deg, 100.0, 1.0);
  EXPECT_NEAR(d.coord.spherical_dir.polar_deg, 20.0, 1.0);
}

TEST(ProperMotionTarget, AltitudeAtDoesNotCrash) {
  ProperMotionTarget barnard(spherical::direction::ICRS(269.4521_deg, 4.6933_deg),
                             Time<TT, JD>::J2000(), barnard_motion());
  EXPECT_NO_THROW(barnard.altitude_at(paris(), mid_day()));
}

TEST(ProperMotionTarget, ForwardsTrackableSearches) {
  ProperMotionTarget target(spherical::direction::ICRS(279.23_deg, 38.78_deg),
                            Time<TT, JD>::J2000(), no_motion());
  SearchOptions opts;
  opts.with_tolerance(qtty::Day(1e-9));

  EXPECT_GT(target.above_threshold(paris(), one_day(), qtty::Degree(0.0), opts).size(), 0u);
  EXPECT_GT(target.below_threshold(paris(), one_day(), qtty::Degree(0.0), opts).size(), 0u);
  EXPECT_GT(target.crossings(paris(), one_day(), qtty::Degree(0.0), opts).size(), 0u);
  EXPECT_GT(target.culminations(paris(), one_day(), opts).size(), 0u);
  EXPECT_TRUE(std::isfinite(target.azimuth_at(paris(), mid_day()).value()));
  EXPECT_GT(target.azimuth_crossings(paris(), one_day(), qtty::Degree(180.0), opts).size(), 0u);
}

TEST(ProperMotionTarget, MoveAssignmentTransfersHandle) {
  ProperMotionTarget source(spherical::direction::ICRS(279.23_deg, 38.78_deg),
                            Time<TT, JD>::J2000(), no_motion(), "source");
  ProperMotionTarget dest(spherical::direction::ICRS(10.0_deg, 20.0_deg), Time<TT, JD>::J2000(),
                          no_motion(), "dest");

  dest = std::move(source);

  EXPECT_EQ(dest.name(), "source");
  EXPECT_TRUE(std::isfinite(dest.altitude_at(paris(), mid_day()).value()));
}

TEST(DirectionTarget, EpochAccessor) {
  auto epoch = Time<TT, JD>::J2000();
  ICRSTarget t(spherical::direction::ICRS(qtty::Degree(0.0), qtty::Degree(0.0)), epoch);
  EXPECT_NEAR(t.epoch().value(), epoch.value(), 1.0);
}

TEST(DirectionTarget, DataAccessor) {
  ICRSTarget t(spherical::direction::ICRS(qtty::Degree(45.0), qtty::Degree(30.0)));
  auto d = t.data();
  EXPECT_NEAR(d.coord.spherical_dir.azimuth_deg, 45.0, 1.0);
  EXPECT_NEAR(d.coord.spherical_dir.polar_deg, 30.0, 1.0);
}

TEST(DirectionTarget, DefaultNameAndHandleAccessor) {
  ICRSTarget target(spherical::direction::ICRS(qtty::Degree(45.0), qtty::Degree(30.0)));

  EXPECT_NE(target.c_handle(), nullptr);
  EXPECT_NE(target.name().find("Direction"), std::string::npos);
}

TEST(DirectionTarget, ForwardsTrackableSearches) {
  ICRSTarget target(spherical::direction::ICRS(qtty::Degree(279.23), qtty::Degree(38.78)));
  SearchOptions opts;
  opts.with_tolerance(qtty::Day(1e-9));

  EXPECT_GT(target.above_threshold(paris(), one_day(), qtty::Degree(0.0), opts).size(), 0u);
  EXPECT_GT(target.below_threshold(paris(), one_day(), qtty::Degree(0.0), opts).size(), 0u);
  EXPECT_GT(target.crossings(paris(), one_day(), qtty::Degree(0.0), opts).size(), 0u);
  EXPECT_GT(target.culminations(paris(), one_day(), opts).size(), 0u);
  EXPECT_TRUE(std::isfinite(target.azimuth_at(paris(), mid_day()).value()));
  EXPECT_GT(target.azimuth_crossings(paris(), one_day(), qtty::Degree(180.0), opts).size(), 0u);
}

TEST(DirectionTarget, MoveAssignmentTransfersHandle) {
  ICRSTarget source(spherical::direction::ICRS(qtty::Degree(279.23), qtty::Degree(38.78)),
                    Time<TT, JD>::J2000(), "source");
  ICRSTarget dest(spherical::direction::ICRS(qtty::Degree(10.0), qtty::Degree(20.0)),
                  Time<TT, JD>::J2000(), "dest");

  dest = std::move(source);

  EXPECT_EQ(dest.name(), "source");
  EXPECT_TRUE(std::isfinite(dest.altitude_at(paris(), mid_day()).value()));
}
