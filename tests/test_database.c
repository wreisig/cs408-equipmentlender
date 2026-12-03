#include "database.h"
#include "unity.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *db_path;

void setUp(void) {
  char path[512];
  (void)snprintf(path, sizeof(path), "%s", db_path);
  (void)remove(path);
  TEST_ASSERT_EQUAL_INT(0, database_initialize(db_path));
  TEST_ASSERT_EQUAL_INT(0, database_seed_demo(db_path));
}

void tearDown(void) {}

static void test_schema_initialization_is_repeatable(void) {
  int table_count = 0;
  TEST_ASSERT_EQUAL_INT(0, database_initialize(db_path));
  TEST_ASSERT_EQUAL_INT(0, database_table_count(db_path, &table_count));
  TEST_ASSERT_EQUAL_INT(5, table_count);
}

static void test_demo_seed_is_repeatable_and_searchable(void) {
  char json[16384];
  int row_count = 0;
  TEST_ASSERT_EQUAL_INT(0, database_seed_demo(db_path));
  TEST_ASSERT_EQUAL_INT(0, database_equipment_search(db_path, "", "", "", "",
                                                     json, sizeof(json), &row_count));
  TEST_ASSERT_EQUAL_INT(3, row_count);
  TEST_ASSERT_NOT_NULL(strstr(json, "Analog Synthesizer"));
}

static void test_equipment_create_update_and_delete(void) {
  char json[16384];
  int equipment_id = 0;
  TEST_ASSERT_EQUAL_INT(0, database_equipment_create(
      db_path, "Test Camera", "Camera for tests", "Media", "Good", "Available",
      "Test Room", &equipment_id));
  TEST_ASSERT_GREATER_THAN_INT(0, equipment_id);
  TEST_ASSERT_EQUAL_INT(0, database_equipment_update(
      db_path, equipment_id, "Updated Camera", "Updated description", "Media",
      "Fair", "Available", "Studio"));
  TEST_ASSERT_EQUAL_INT(0, database_equipment_json(db_path, equipment_id, json,
                                                   sizeof(json)));
  TEST_ASSERT_NOT_NULL(strstr(json, "Updated Camera"));
  TEST_ASSERT_EQUAL_INT(0, database_equipment_delete(db_path, equipment_id));
  TEST_ASSERT_EQUAL_INT(2, database_equipment_json(db_path, equipment_id, json,
                                                   sizeof(json)));
}

static void test_search_applies_name_and_status_filters(void) {
  char json[16384];
  int row_count = 0;
  TEST_ASSERT_EQUAL_INT(0, database_equipment_search(
      db_path, "laptop", "", "", "Maintenance", json, sizeof(json), &row_count));
  TEST_ASSERT_EQUAL_INT(1, row_count);
  TEST_ASSERT_NOT_NULL(strstr(json, "Laptop Computer"));
  TEST_ASSERT_EQUAL_INT(0, database_equipment_search(
      db_path, "not-present", "", "", "", json, sizeof(json), &row_count));
  TEST_ASSERT_EQUAL_INT(0, row_count);
  TEST_ASSERT_EQUAL_STRING("[]", json);
}

static void test_loan_requires_available_equipment_and_return_restores_status(void) {
  char json[16384];
  int loan_id = 0;
  TEST_ASSERT_EQUAL_INT(0, database_loan_create(
      db_path, 1, "Test Borrower", "test@example.com", "2026-12-31", &loan_id));
  TEST_ASSERT_GREATER_THAN_INT(0, loan_id);
  TEST_ASSERT_EQUAL_INT(1, database_loan_create(
      db_path, 1, "Second Borrower", "second@example.com", "2026-12-31", &loan_id));
  TEST_ASSERT_EQUAL_INT(0, database_equipment_json(db_path, 1, json, sizeof(json)));
  TEST_ASSERT_NOT_NULL(strstr(json, "\"status\":\"Borrowed\""));
  TEST_ASSERT_EQUAL_INT(0, database_loan_return_equipment(db_path, 1));
  TEST_ASSERT_EQUAL_INT(0, database_equipment_json(db_path, 1, json, sizeof(json)));
  TEST_ASSERT_NOT_NULL(strstr(json, "\"status\":\"Available\""));
}

static void test_maintenance_blocks_loans_until_completion(void) {
  char json[16384];
  int maintenance_id = 0, loan_id = 0;
  TEST_ASSERT_EQUAL_INT(0, database_maintenance_create(
      db_path, 1, "Repair item", "2026-12-01", 12.50, &maintenance_id));
  TEST_ASSERT_GREATER_THAN_INT(0, maintenance_id);
  TEST_ASSERT_EQUAL_INT(0, database_maintenance_update(
      db_path, maintenance_id, "Repair completed", 15.00));
  TEST_ASSERT_EQUAL_INT(1, database_loan_create(
      db_path, 1, "Blocked Borrower", "blocked@example.com", "2026-12-31",
      &loan_id));
  TEST_ASSERT_EQUAL_INT(0, database_maintenance_json(db_path, json, sizeof(json)));
  TEST_ASSERT_NOT_NULL(strstr(json, "Repair completed"));
  TEST_ASSERT_EQUAL_INT(0, database_maintenance_complete(db_path, maintenance_id));
  TEST_ASSERT_EQUAL_INT(0, database_equipment_json(db_path, 1, json, sizeof(json)));
  TEST_ASSERT_NOT_NULL(strstr(json, "\"status\":\"Available\""));
}

static void test_dashboard_and_loan_history_are_available(void) {
  char json[16384];
  int loan_id = 0;
  TEST_ASSERT_EQUAL_INT(0, database_loan_create(
      db_path, 1, "History Borrower", "history@example.com", "2026-12-31",
      &loan_id));
  TEST_ASSERT_EQUAL_INT(0, database_loans_json(db_path, json, sizeof(json)));
  TEST_ASSERT_NOT_NULL(strstr(json, "History Borrower"));
  TEST_ASSERT_EQUAL_INT(0, database_dashboard_json(db_path, json, sizeof(json)));
  TEST_ASSERT_NOT_NULL(strstr(json, "\"total\":3"));
  TEST_ASSERT_NOT_NULL(strstr(json, "\"active_loans\":2"));
}

int main(int argc, char **argv) {
  if (argc != 2) {
    fprintf(stderr, "Usage: %s DATABASE_PATH\n", argv[0]);
    return EXIT_FAILURE;
  }
  db_path = argv[1];
  UNITY_BEGIN();
  RUN_TEST(test_schema_initialization_is_repeatable);
  RUN_TEST(test_demo_seed_is_repeatable_and_searchable);
  RUN_TEST(test_equipment_create_update_and_delete);
  RUN_TEST(test_search_applies_name_and_status_filters);
  RUN_TEST(test_loan_requires_available_equipment_and_return_restores_status);
  RUN_TEST(test_maintenance_blocks_loans_until_completion);
  RUN_TEST(test_dashboard_and_loan_history_are_available);
  return UNITY_END();
}
