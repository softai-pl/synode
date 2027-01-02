#include "pl/softai/synode/cli/learn_catalog.hpp"

#include <sqlite3.h>

#include <chrono>
#include <stdexcept>

namespace pl::softai::synode::cli {
namespace {

std::string now() {
  return std::to_string(std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()));
}

sqlite3* open_db(const std::filesystem::path& path) {
  std::filesystem::create_directories(path.parent_path());
  sqlite3* db = nullptr;
  if (sqlite3_open(path.c_str(), &db) != SQLITE_OK) {
    std::string message = db == nullptr ? "sqlite open failed" : sqlite3_errmsg(db);
    if (db != nullptr) {
      sqlite3_close(db);
    }
    throw std::runtime_error(message);
  }
  const char* schema =
      "CREATE TABLE IF NOT EXISTS lessons ("
      "id INTEGER PRIMARY KEY, created_at TEXT NOT NULL, teacher TEXT NOT NULL, "
      "label REAL NOT NULL, note TEXT NOT NULL, supplement TEXT NOT NULL, "
      "docs TEXT NOT NULL, runtime TEXT NOT NULL);"
      "CREATE TABLE IF NOT EXISTS checkpoints ("
      "id INTEGER PRIMARY KEY, created_at TEXT NOT NULL, weights TEXT NOT NULL, "
      "score REAL, lessons TEXT);";
  char* error = nullptr;
  if (sqlite3_exec(db, schema, nullptr, nullptr, &error) != SQLITE_OK) {
    std::string message = error == nullptr ? "sqlite schema failed" : error;
    sqlite3_free(error);
    sqlite3_close(db);
    throw std::runtime_error(message);
  }
  return db;
}

}  // namespace

LearnCatalog::LearnCatalog(std::filesystem::path path) : path_(std::move(path)) {
  sqlite3* db = open_db(path_);
  sqlite3_close(db);
}

void LearnCatalog::record_lesson(const Lesson& lesson, const std::string& docs, const std::string& runtime) {
  sqlite3* db = open_db(path_);
  sqlite3_stmt* stmt = nullptr;
  const char* sql =
      "INSERT INTO lessons(created_at, teacher, label, note, supplement, docs, runtime) VALUES (?,?,?,?,?,?,?)";
  if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
    sqlite3_close(db);
    throw std::runtime_error("sqlite lesson insert failed");
  }
  const std::string created = now();
  sqlite3_bind_text(stmt, 1, created.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 2, lesson.teacher.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_double(stmt, 3, lesson.label);
  sqlite3_bind_text(stmt, 4, lesson.note.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 5, lesson.supplement.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 6, docs.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 7, runtime.c_str(), -1, SQLITE_TRANSIENT);
  const int stepped = sqlite3_step(stmt);
  sqlite3_finalize(stmt);
  sqlite3_close(db);
  if (stepped != SQLITE_DONE) {
    throw std::runtime_error("sqlite lesson insert failed");
  }
}

void LearnCatalog::record_checkpoint(const std::filesystem::path& weights, std::optional<float> score,
                                     const std::filesystem::path& lessons) {
  sqlite3* db = open_db(path_);
  sqlite3_stmt* stmt = nullptr;
  const char* sql = "INSERT INTO checkpoints(created_at, weights, score, lessons) VALUES (?,?,?,?)";
  if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
    sqlite3_close(db);
    throw std::runtime_error("sqlite checkpoint insert failed");
  }
  const std::string created = now();
  const std::string weights_text = weights.string();
  const std::string lessons_text = lessons.string();
  sqlite3_bind_text(stmt, 1, created.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 2, weights_text.c_str(), -1, SQLITE_TRANSIENT);
  if (score) {
    sqlite3_bind_double(stmt, 3, *score);
  } else {
    sqlite3_bind_null(stmt, 3);
  }
  sqlite3_bind_text(stmt, 4, lessons_text.c_str(), -1, SQLITE_TRANSIENT);
  const int stepped = sqlite3_step(stmt);
  sqlite3_finalize(stmt);
  sqlite3_close(db);
  if (stepped != SQLITE_DONE) {
    throw std::runtime_error("sqlite checkpoint insert failed");
  }
}

std::vector<std::string> LearnCatalog::recent_lessons(int limit) const {
  sqlite3* db = open_db(path_);
  sqlite3_stmt* stmt = nullptr;
  const char* sql = "SELECT created_at, teacher, label, supplement FROM lessons ORDER BY id DESC LIMIT ?";
  if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
    sqlite3_close(db);
    throw std::runtime_error("sqlite lesson query failed");
  }
  sqlite3_bind_int(stmt, 1, limit);
  std::vector<std::string> lines;
  while (sqlite3_step(stmt) == SQLITE_ROW) {
    const char* created = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
    const char* teacher = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
    const double label = sqlite3_column_double(stmt, 2);
    const char* supplement = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
    lines.push_back(std::string(created == nullptr ? "" : created) + " | " + (teacher == nullptr ? "" : teacher) + " | " +
                    std::to_string(label) + " | " + (supplement == nullptr ? "" : supplement));
  }
  sqlite3_finalize(stmt);
  sqlite3_close(db);
  return lines;
}

}  // namespace pl::softai::synode::cli
