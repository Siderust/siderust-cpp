#include <gtest/gtest.h>
#include <siderust/siderust.hpp>
#include <sstream>

using namespace siderust;

// ============================================================================
// AstroContext — default construction and model query
// ============================================================================

TEST(AstroContext, DefaultCppConstructor) {
  // The C++ default-constructed AstroContext uses IAU 2006A.
  AstroContext ctx;
  EXPECT_EQ(ctx.model(), EarthOrientationModel::Iau2006A);
}

TEST(AstroContext, ExplicitModelConstructor) {
  AstroContext ctx(EarthOrientationModel::Iau2000B);
  EXPECT_EQ(ctx.model(), EarthOrientationModel::Iau2000B);
}

TEST(AstroContext, FromDefaultFfi) {
  // from_default_ffi() round-trips through the Rust library's own default.
  // We just check that it returns without throwing and yields a valid model.
  auto ctx = AstroContext::from_default_ffi();
  // The Rust default must be one of the known models.
  auto m = static_cast<int32_t>(ctx.model());
  EXPECT_GE(m, 0);
  EXPECT_LE(m, 3);
}

TEST(AstroContext, OwnedFfiContextDefaultModel) {
  // OwnedFfiContext default constructor should call siderust_context_create_default.
  detail::OwnedFfiContext fctx;
  EXPECT_NE(fctx.get(), nullptr);
  // model() should return a valid enum value.
  auto m = static_cast<int32_t>(fctx.model());
  EXPECT_GE(m, 0);
  EXPECT_LE(m, 3);
}

TEST(AstroContext, OwnedFfiContextModelRoundtrip) {
  // Context created with IAU 2000A should report IAU 2000A back.
  detail::OwnedFfiContext fctx(EarthOrientationModel::Iau2000A);
  EXPECT_EQ(fctx.model(), EarthOrientationModel::Iau2000A);
}

TEST(FfiCore, CheckStatusTranslatesAllKnownErrors) {
  EXPECT_NO_THROW(check_status(SIDERUST_STATUS_T_OK, "ok"));
  EXPECT_THROW(check_status(SIDERUST_STATUS_T_NULL_POINTER, "op"), NullPointerError);
  EXPECT_THROW(check_status(SIDERUST_STATUS_T_INVALID_FRAME, "op"), InvalidFrameError);
  EXPECT_THROW(check_status(SIDERUST_STATUS_T_INVALID_CENTER, "op"), InvalidCenterError);
  EXPECT_THROW(check_status(SIDERUST_STATUS_T_TRANSFORM_FAILED, "op"), TransformFailedError);
  EXPECT_THROW(check_status(SIDERUST_STATUS_T_INVALID_BODY, "op"), InvalidBodyError);
  EXPECT_THROW(check_status(SIDERUST_STATUS_T_UNKNOWN_STAR, "op"), UnknownStarError);
  EXPECT_THROW(check_status(SIDERUST_STATUS_T_INVALID_PERIOD, "op"), InvalidPeriodError);
  EXPECT_THROW(check_status(SIDERUST_STATUS_T_ALLOCATION_FAILED, "op"), AllocationFailedError);
  EXPECT_THROW(check_status(SIDERUST_STATUS_T_INVALID_ARGUMENT, "op"), InvalidArgumentError);
  EXPECT_THROW(check_status(SIDERUST_STATUS_T_INTERNAL_PANIC, "op"), InternalPanicError);
  EXPECT_THROW(check_status(SIDERUST_STATUS_T_DATA_ERROR, "op"), DataLoadError);
  EXPECT_THROW(check_status(SIDERUST_STATUS_T_OUT_OF_RANGE, "op"), OutOfRangeError);
  EXPECT_THROW(check_status(SIDERUST_STATUS_T_NO_EOP_DATA, "op"), NoEopDataError);
  EXPECT_THROW(check_status(SIDERUST_STATUS_T_INVALID_DIMENSION, "op"), InvalidDimensionError);
  const auto unknown_status =
      static_cast<siderust_status_t>(9999); // NOLINT(clang-analyzer-optin.core.EnumCastOutOfRange)
  EXPECT_THROW(check_status(unknown_status, "op"), SiderustException);
}

TEST(FfiCore, EnumStreamOperatorsCoverKnownAndUnknownValues) {
  const auto unknown_crossing =
      static_cast<CrossingDirection>(999); // NOLINT(clang-analyzer-optin.core.EnumCastOutOfRange)
  const auto unknown_culmination =
      static_cast<CulminationKind>(999); // NOLINT(clang-analyzer-optin.core.EnumCastOutOfRange)
  const auto unknown_eop_model = static_cast<EarthOrientationModel>(
      999); // NOLINT(clang-analyzer-optin.core.EnumCastOutOfRange)

  std::ostringstream os;
  os << CrossingDirection::Rising << ' ' << CrossingDirection::Setting << ' ' << unknown_crossing
     << ' ' << CulminationKind::Max << ' ' << CulminationKind::Min << ' ' << unknown_culmination
     << ' ' << EarthOrientationModel::Iau2000A << ' ' << EarthOrientationModel::Iau2000B << ' '
     << EarthOrientationModel::Iau2006 << ' ' << EarthOrientationModel::Iau2006A << ' '
     << unknown_eop_model;

  const auto text = os.str();
  EXPECT_NE(text.find("rising"), std::string::npos);
  EXPECT_NE(text.find("setting"), std::string::npos);
  EXPECT_NE(text.find("max"), std::string::npos);
  EXPECT_NE(text.find("min"), std::string::npos);
  EXPECT_NE(text.find("Iau2000A"), std::string::npos);
  EXPECT_NE(text.find("Iau2000B"), std::string::npos);
  EXPECT_NE(text.find("Iau2006"), std::string::npos);
  EXPECT_NE(text.find("Unknown"), std::string::npos);
}
