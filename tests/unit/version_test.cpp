#include <gtest/gtest.h>
#include "branchlab/version.h"

TEST(Version, ReportsInitialVersion) {
  EXPECT_EQ(branchlab::version(), "0.0.1");
}