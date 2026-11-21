include(cmake/Tests)
aw_test_target(NAME smlq TESTS_SOURCE smlq_tests.cpp LINK_TARGET aw::smlq::smlq_core)
