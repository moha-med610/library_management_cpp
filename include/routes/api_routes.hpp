#pragma once

#include "repositories/library_repository.hpp"

#include <crow.h>

namespace library {

void register_api_routes(crow::SimpleApp& app, const LibraryRepository& repository);

} // namespace library
