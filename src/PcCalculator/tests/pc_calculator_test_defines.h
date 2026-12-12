#pragma once

#define PCPITCHES_LAMBDA_EQ  int it = 0; \
    auto run = [&]{ \
        v1.normalize(); \
        ASSERT_EQ(v1.size(), v2.size()); \
        EXPECT_EQ(v1, v2) <<"Fall at it = "<<it << "\nWaited: "<<v2<<"\nReceived: "<<v1; \
        ++it; \
    };
