#include <gtest/gtest.h>
#include "test_helpers.hpp"

using namespace zero2prod::testing;

namespace {

drogon::HttpResponsePtr postSubscriber(const std::string &body) {
    auto client = newClient(TestApp::instance().baseUrl());
    auto req = drogon::HttpRequest::newHttpRequest();
    req->setMethod(drogon::Post);
    req->setPath("/subscriptions");
    req->setContentTypeCode(drogon::CT_APPLICATION_JSON);
    req->setBody(body);
    auto [result, response] = client->sendRequest(req, 3.0);
    EXPECT_EQ(result, drogon::ReqResult::Ok);
    return response;
}

void truncateSubscriptions() {
    pqxx::connection c(databaseUrl());
    pqxx::work txn(c);
    txn.exec("TRUNCATE subscriptions");
    txn.commit();
}

}  // namespace

TEST(Subscribe, Returns200ForValidJsonData) {
    truncateSubscriptions();
    auto response = postSubscriber(R"({"email":"ursula@example.com","name":"Ursula Le Guin"})");
    ASSERT_TRUE(response);
    EXPECT_EQ(response->statusCode(), drogon::k200OK);
}

TEST(Subscribe, Returns400WhenFieldsAreMissing) {
    for (const char *body : {R"({"name":"Ursula"})", R"({"email":"a@b.com"})", R"({})"}) {
        auto response = postSubscriber(body);
        ASSERT_TRUE(response);
        EXPECT_EQ(response->statusCode(), drogon::k400BadRequest) << body;
    }
}

TEST(Subscribe, PersistsTheNewSubscriber) {
    truncateSubscriptions();
    auto response = postSubscriber(R"({"email":"ursula@example.com","name":"Ursula Le Guin"})");
    ASSERT_TRUE(response);
    ASSERT_EQ(response->statusCode(), drogon::k200OK);

    pqxx::connection verify(databaseUrl());
    pqxx::nontransaction txn(verify);
    auto row = txn.exec("SELECT email, name, status FROM subscriptions").one_row();
    EXPECT_EQ(row["email"].as<std::string>(), "ursula@example.com");
    EXPECT_EQ(row["name"].as<std::string>(), "Ursula Le Guin");
    EXPECT_EQ(row["status"].as<std::string>(), "pending_confirmation");
}

TEST(Subscribe, Returns409ForDuplicateEmail) {
    truncateSubscriptions();
    auto first = postSubscriber(R"({"email":"ursula@example.com","name":"Ursula"})");
    auto second = postSubscriber(R"({"email":"ursula@example.com","name":"Ursula Again"})");
    ASSERT_TRUE(first && second);
    EXPECT_EQ(first->statusCode(), drogon::k200OK);
    EXPECT_EQ(second->statusCode(), drogon::k409Conflict);
}
