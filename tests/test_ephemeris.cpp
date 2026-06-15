#include <cmath>
#include <cstdlib>
#include <fstream>
#include <gtest/gtest.h>
#include <siderust/siderust.hpp>
#include <vector>

using namespace siderust;

namespace {

std::string runtime_bsp_fixture() {
  if (const char *env = std::getenv("SIDERUST_BSP_PATH"); env != nullptr && env[0] != '\0') {
    return env;
  }
  return {};
}

std::vector<uint8_t> read_binary_file(const std::string &path) {
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  if (!file) {
    return {};
  }
  const auto size = static_cast<std::size_t>(file.tellg());
  file.seekg(0);
  std::vector<uint8_t> buf(size);
  file.read(reinterpret_cast<char *>(buf.data()), static_cast<std::streamsize>(size));
  return buf;
}

} // namespace

// ============================================================================
// Typed API
// ============================================================================

TEST(Ephemeris, EarthHeliocentric) {
  auto jd = Time<TT, JD>::J2000();
  auto pos = ephemeris::earth_heliocentric(jd);

  // Compile-time type checks
  static_assert(std::is_same_v<decltype(pos),
                               cartesian::position::EclipticMeanJ2000<qtty::AstronomicalUnit>>);
  static_assert(std::is_same_v<decltype(pos.comp_x), qtty::AstronomicalUnit>);

  // Value check — distance should be ~1 AU
  double r = std::sqrt(pos.x().value() * pos.x().value() + pos.y().value() * pos.y().value() +
                       pos.z().value() * pos.z().value());
  EXPECT_NEAR(r, 1.0, 0.02);

  // Unit conversion: AU -> Kilometer (on individual component)
  qtty::Kilometer x_km = pos.comp_x.to<qtty::Kilometer>();
  // x_km is one component, not the full distance; just verify conversion works
  EXPECT_NEAR(x_km.value(), pos.x().value() * 1.495978707e8, 1e3);

  // Total distance in km should be ~1 AU ≈ 149.6M km
  double r_km = r * 1.495978707e8;
  EXPECT_NEAR(r_km, 1.496e8, 3e6);
}

TEST(Ephemeris, MoonGeocentric) {
  auto jd = Time<TT, JD>::J2000();
  auto pos = ephemeris::moon_geocentric(jd);

  static_assert(
      std::is_same_v<decltype(pos), cartesian::position::MoonGeocentric<qtty::Kilometer>>);
  static_assert(std::is_same_v<decltype(pos.comp_x), qtty::Kilometer>);

  double r = std::sqrt(pos.x().value() * pos.x().value() + pos.y().value() * pos.y().value() +
                       pos.z().value() * pos.z().value());
  EXPECT_NEAR(r, 384400.0, 25000.0);
}

// ============================================================================
// RuntimeEphemeris — type correctness and error handling
// ============================================================================

TEST(RuntimeEphemeris, InvalidBspThrows) {
  // Passing garbage bytes must throw DataLoadError, not crash.
  const uint8_t bad[] = {0x00, 0x01, 0x02, 0x03};
  EXPECT_THROW(RuntimeEphemeris(bad, sizeof(bad)), DataLoadError);
}

TEST(RuntimeEphemeris, InvalidPathThrows) {
  EXPECT_THROW(RuntimeEphemeris("/nonexistent/path/de440.bsp"), DataLoadError);
}

TEST(RuntimeEphemeris, CartesianVelocityFieldsExist) {
  // Structural check: CartesianVelocity must expose vx, vy, vz, frame.
  CartesianVelocity v{1.0, 2.0, 3.0, SIDERUST_FRAME_T_ECLIPTIC_MEAN_J2000};
  EXPECT_DOUBLE_EQ(v.vx, 1.0);
  EXPECT_DOUBLE_EQ(v.vy, 2.0);
  EXPECT_DOUBLE_EQ(v.vz, 3.0);
}

TEST(RuntimeEphemeris, LoadedFromBspQueriesFiniteStates) {
  const std::string path = runtime_bsp_fixture();
  if (path.empty()) {
    GTEST_SKIP() << "Set SIDERUST_BSP_PATH to a JPL DE BSP file.";
  }

  RuntimeEphemeris eph(path);
  ASSERT_TRUE(static_cast<bool>(eph));

  const auto jd = Time<TT, JD>::J2000();
  const auto sun = eph.sun_barycentric(jd);
  const auto earth_bary = eph.earth_barycentric(jd);
  const auto earth_helio = eph.earth_heliocentric(jd);
  const auto moon = eph.moon_geocentric(jd);
  const auto vel = eph.earth_barycentric_velocity(jd);

  EXPECT_TRUE(std::isfinite(sun.x().value()));
  EXPECT_TRUE(std::isfinite(earth_bary.x().value()));
  EXPECT_NEAR(earth_helio.distance().value(), 1.0, 0.05);
  EXPECT_NEAR(moon.distance().value(), 384400.0, 50000.0);
  EXPECT_TRUE(std::isfinite(vel.vx));
  EXPECT_EQ(vel.frame, SIDERUST_FRAME_T_ECLIPTIC_MEAN_J2000);
}

TEST(RuntimeEphemeris, LoadFromMemoryBuffer) {
  const std::string path = runtime_bsp_fixture();
  if (path.empty()) {
    GTEST_SKIP() << "Set SIDERUST_BSP_PATH to a JPL DE BSP file.";
  }

  const auto bytes = read_binary_file(path);
  ASSERT_FALSE(bytes.empty());

  RuntimeEphemeris eph(bytes.data(), bytes.size());
  ASSERT_TRUE(static_cast<bool>(eph));

  const auto jd = Time<TT, JD>::J2000();
  EXPECT_NEAR(eph.earth_heliocentric(jd).distance().value(), 1.0, 0.05);
}

TEST(RuntimeEphemeris, MoveSemanticsTransferHandle) {
  const std::string path = runtime_bsp_fixture();
  if (path.empty()) {
    GTEST_SKIP() << "Set SIDERUST_BSP_PATH to a JPL DE BSP file.";
  }

  RuntimeEphemeris eph1(path);
  RuntimeEphemeris eph2(std::move(eph1));
  EXPECT_FALSE(static_cast<bool>(eph1));
  EXPECT_TRUE(static_cast<bool>(eph2));

  const auto jd = Time<TT, JD>::J2000();
  EXPECT_NO_THROW(eph2.sun_barycentric(jd));
}

TEST(RuntimeEphemeris, MoveAssignmentReleasesOldHandle) {
  const std::string path = runtime_bsp_fixture();
  if (path.empty()) {
    GTEST_SKIP() << "Set SIDERUST_BSP_PATH to a JPL DE BSP file.";
  }

  RuntimeEphemeris eph1(path);
  RuntimeEphemeris eph2(path);
  eph2 = std::move(eph1);
  EXPECT_FALSE(static_cast<bool>(eph1));
  EXPECT_TRUE(static_cast<bool>(eph2));
  EXPECT_NO_THROW(eph2.moon_geocentric(Time<TT, JD>::J2000()));
}
