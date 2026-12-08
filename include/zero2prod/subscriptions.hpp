#pragma once
#include <pqxx/pqxx>

#include <memory>

namespace zero2prod {

void registerSubscriptionRoutes(std::shared_ptr<pqxx::connection> db);

}  // namespace zero2prod
