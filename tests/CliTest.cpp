#include <gtest/gtest.h>

#include "nc/Cli.hpp"

namespace {
// A fresh parser and fresh options for every test.
class CliTest : public testing::Test {
protected:
    CliTest() { nc::configure_cli(app, options); }

    CLI::App app;
    nc::Options options;
};

TEST_F(CliTest, ReadsHostAndPort) {
    app.parse("localhost 9000");

    EXPECT_EQ(options.host, "localhost");
    EXPECT_EQ(options.port, 9000);
    EXPECT_EQ(options.listen_port, 0);
}

TEST_F(CliTest, ReadsListenPort) {
    app.parse("-l 9000");

    EXPECT_EQ(options.listen_port, 9000);
    EXPECT_TRUE(options.host.empty());
    EXPECT_EQ(options.port, 0);
}

TEST_F(CliTest, FlagsAreOffByDefault) {
    app.parse("localhost 9000");

    EXPECT_FALSE(options.verbose);
    EXPECT_FALSE(options.shutdown_on_eof);
}

TEST_F(CliTest, ReadsFlags) {
    app.parse("-v -N localhost 9000");

    EXPECT_TRUE(options.verbose);
    EXPECT_TRUE(options.shutdown_on_eof);
}

TEST_F(CliTest, AcceptsLowestAndHighestPort) {
    app.parse("localhost 1");
    EXPECT_EQ(options.port, 1);

    app.parse("localhost 65535");
    EXPECT_EQ(options.port, 65535);
}

TEST_F(CliTest, RejectsMissingArguments) {
    EXPECT_THROW(app.parse(""), CLI::ValidationError);
    EXPECT_THROW(app.parse("localhost"), CLI::ValidationError);
}

TEST_F(CliTest, RejectsInvalidPorts) {
    EXPECT_THROW(app.parse("localhost 0"), CLI::ValidationError);
    EXPECT_THROW(app.parse("localhost 65536"), CLI::ValidationError);
    EXPECT_THROW(app.parse("localhost abc"), CLI::ValidationError);
    EXPECT_THROW(app.parse("-l 0"), CLI::ValidationError);
}

TEST_F(CliTest, RejectsListenWithHost) {
    EXPECT_THROW(app.parse("-l 9000 localhost 80"), CLI::ExcludesError);
}

TEST_F(CliTest, RejectsUnknownOption) {
    EXPECT_THROW(app.parse("--bogus localhost 9000"), CLI::ExtrasError);
}
} // namespace
