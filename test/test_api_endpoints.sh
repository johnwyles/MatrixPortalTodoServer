#!/bin/bash

# Test all API endpoints thoroughly
# Usage: ./test_api_endpoints.sh [IP_ADDRESS]

IP="${1:-192.168.1.100}"
BASE_URL="http://$IP"

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

TESTS_PASSED=0
TESTS_FAILED=0

test_result() {
    if [ $1 -eq 0 ]; then
        echo -e "  ${GREEN}✓${NC} $2"
        TESTS_PASSED=$((TESTS_PASSED + 1))
    else
        echo -e "  ${RED}✗${NC} $2"
        echo -e "    Response: ${3:0:100}"
        TESTS_FAILED=$((TESTS_FAILED + 1))
    fi
}

echo "Testing API Endpoints on $BASE_URL"
echo "===================================="

# Clear any existing TODOs first
echo -e "\n${YELLOW}Cleanup: Clearing existing TODOs${NC}"
TODOS=$(curl -s "$BASE_URL/api/todos" | grep -oE '"id":[0-9]+' | grep -oE '[0-9]+')
for id in $TODOS; do
    curl -s -X DELETE "$BASE_URL/api/todos/$id" > /dev/null 2>&1
done

# Test 1: Create TODOs
echo -e "\n${BLUE}1. Testing TODO Creation${NC}"

RESPONSE=$(curl -s -X POST -H "Content-Type: application/json" \
    -d '{"text":"First TODO"}' "$BASE_URL/api/todos")
echo "$RESPONSE" | grep -q "success"
test_result $? "Create first TODO" "$RESPONSE"
TODO1=$(echo "$RESPONSE" | grep -oE '"id":[0-9]+' | grep -oE '[0-9]+' | head -1)

RESPONSE=$(curl -s -X POST -H "Content-Type: application/json" \
    -d '{"text":"Second TODO"}' "$BASE_URL/api/todos")
echo "$RESPONSE" | grep -q "success"
test_result $? "Create second TODO" "$RESPONSE"
TODO2=$(echo "$RESPONSE" | grep -oE '"id":[0-9]+' | grep -oE '[0-9]+' | head -1)

RESPONSE=$(curl -s -X POST -H "Content-Type: application/json" \
    -d '{"text":"Third TODO with longer text content"}' "$BASE_URL/api/todos")
echo "$RESPONSE" | grep -q "success"
test_result $? "Create TODO with long text" "$RESPONSE"
TODO3=$(echo "$RESPONSE" | grep -oE '"id":[0-9]+' | grep -oE '[0-9]+' | head -1)

# Test 2: Get all TODOs
echo -e "\n${BLUE}2. Testing GET /api/todos${NC}"

RESPONSE=$(curl -s "$BASE_URL/api/todos")
echo "$RESPONSE" | grep -q '"todos":\['
test_result $? "GET returns todos array" "$RESPONSE"

COUNT=$(echo "$RESPONSE" | grep -o '"id"' | wc -l)
if [ "$COUNT" -ge 3 ]; then
    test_result 0 "Found $COUNT TODOs (expected >= 3)"
else
    test_result 1 "Found only $COUNT TODOs (expected >= 3)" "$RESPONSE"
fi

# Test 3: Toggle TODO status
echo -e "\n${BLUE}3. Testing PUT /api/todos/{id}/toggle${NC}"

if [ -n "$TODO1" ]; then
    RESPONSE=$(curl -s -X PUT "$BASE_URL/api/todos/$TODO1/toggle")
    echo "$RESPONSE" | grep -q "success"
    test_result $? "Toggle TODO $TODO1 status" "$RESPONSE"
    
    # Verify toggle worked
    RESPONSE=$(curl -s "$BASE_URL/api/todos")
    if echo "$RESPONSE" | grep -q '"done":true'; then
        test_result 0 "TODO marked as done"
    else
        test_result 1 "TODO not marked as done" "$RESPONSE"
    fi
else
    test_result 1 "No TODO ID for toggle test" ""
fi

# Test 4: Update TODO text
echo -e "\n${BLUE}4. Testing PUT /api/todos/{id}${NC}"

if [ -n "$TODO2" ]; then
    RESPONSE=$(curl -s -X PUT -H "Content-Type: application/json" \
        -d '{"text":"Updated TODO text"}' "$BASE_URL/api/todos/$TODO2")
    echo "$RESPONSE" | grep -q "success"
    test_result $? "Update TODO $TODO2 text" "$RESPONSE"
    
    # Verify update worked
    RESPONSE=$(curl -s "$BASE_URL/api/todos")
    if echo "$RESPONSE" | grep -q "Updated TODO text"; then
        test_result 0 "Text successfully updated"
    else
        test_result 1 "Text not updated" "$RESPONSE"
    fi
else
    test_result 1 "No TODO ID for update test" ""
fi

# Test 5: Get statistics
echo -e "\n${BLUE}5. Testing GET /api/stats${NC}"

RESPONSE=$(curl -s "$BASE_URL/api/stats")
echo "$RESPONSE" | grep -q '"total"'
test_result $? "Stats endpoint returns total" "$RESPONSE"

echo "$RESPONSE" | grep -q '"active"'
test_result $? "Stats endpoint returns active count" "$RESPONSE"

echo "$RESPONSE" | grep -q '"freeMemory"'
test_result $? "Stats endpoint returns memory info" "$RESPONSE"

# Test 6: Delete TODO
echo -e "\n${BLUE}6. Testing DELETE /api/todos/{id}${NC}"

if [ -n "$TODO3" ]; then
    RESPONSE=$(curl -s -X DELETE "$BASE_URL/api/todos/$TODO3")
    echo "$RESPONSE" | grep -q "success"
    test_result $? "Delete TODO $TODO3" "$RESPONSE"
    
    # Verify deletion
    RESPONSE=$(curl -s "$BASE_URL/api/todos")
    if ! echo "$RESPONSE" | grep -q "\"id\":$TODO3"; then
        test_result 0 "TODO successfully deleted"
    else
        test_result 1 "TODO still exists after delete" "$RESPONSE"
    fi
else
    test_result 1 "No TODO ID for delete test" ""
fi

# Test 7: Invalid endpoints
echo -e "\n${BLUE}7. Testing Error Handling${NC}"

RESPONSE=$(curl -s "$BASE_URL/api/invalid")
echo "$RESPONSE" | grep -q "error"
test_result $? "404 for invalid endpoint" "$RESPONSE"

RESPONSE=$(curl -s -X DELETE "$BASE_URL/api/todos/99999")
echo "$RESPONSE" | grep -q "error"
test_result $? "Error for non-existent TODO" "$RESPONSE"

RESPONSE=$(curl -s -X POST -H "Content-Type: application/json" \
    -d '{"invalid":"data"}' "$BASE_URL/api/todos")
echo "$RESPONSE" | grep -q "error"
test_result $? "Error for invalid JSON" "$RESPONSE"

# Test 8: Reorder TODO
echo -e "\n${BLUE}8. Testing PUT /api/todos/reorder${NC}"

if [ -n "$TODO1" ] && [ -n "$TODO2" ]; then
    RESPONSE=$(curl -s -X PUT -H "Content-Type: application/json" \
        -d "{\"id\":$TODO1,\"position\":1}" "$BASE_URL/api/todos/reorder")
    echo "$RESPONSE" | grep -q "success"
    test_result $? "Reorder TODO position" "$RESPONSE"
else
    test_result 1 "No TODO IDs for reorder test" ""
fi

# Test 9: Display mode
echo -e "\n${BLUE}9. Testing POST /api/display/mode${NC}"

RESPONSE=$(curl -s -X POST "$BASE_URL/api/display/mode")
echo "$RESPONSE" | grep -q "success"
test_result $? "Change display mode" "$RESPONSE"

# Summary
echo -e "\n===================================="
echo "Test Summary:"
echo -e "${GREEN}Passed: $TESTS_PASSED${NC}"
echo -e "${RED}Failed: $TESTS_FAILED${NC}"

if [ $TESTS_FAILED -eq 0 ]; then
    echo -e "\n${GREEN}All API endpoint tests passed!${NC}"
    exit 0
else
    echo -e "\n${RED}$TESTS_FAILED tests failed${NC}"
    exit 1
fi