#!/bin/bash

# Test HTTP methods (GET, POST, PUT, DELETE) work correctly
# Usage: ./test_http_methods.sh [IP_ADDRESS]

IP="${1:-192.168.1.100}"
BASE_URL="http://$IP"

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

TESTS_PASSED=0
TESTS_FAILED=0

test_result() {
    if [ $1 -eq 0 ]; then
        echo -e "${GREEN}✓${NC} $2"
        TESTS_PASSED=$((TESTS_PASSED + 1))
    else
        echo -e "${RED}✗${NC} $2"
        TESTS_FAILED=$((TESTS_FAILED + 1))
    fi
}

echo "Testing HTTP Methods on $BASE_URL"
echo "=================================="

# Test GET method
echo -e "\n${YELLOW}Testing GET requests:${NC}"

echo -n "1. GET /api/todos... "
RESPONSE=$(curl -s -X GET --connect-timeout 5 "$BASE_URL/api/todos" 2>&1)
if echo "$RESPONSE" | grep -q "todos"; then
    test_result 0 "GET returns JSON with todos array"
else
    test_result 1 "GET failed - Response: ${RESPONSE:0:50}"
fi

# Test POST method with small payload
echo -e "\n${YELLOW}Testing POST requests:${NC}"

echo -n "2. POST /api/todos (small payload)... "
RESPONSE=$(curl -s -X POST \
    --connect-timeout 5 \
    -H "Content-Type: application/json" \
    -d '{"text":"Test"}' \
    "$BASE_URL/api/todos" 2>&1)
    
if echo "$RESPONSE" | grep -qE "(success|id)"; then
    TODO_ID=$(echo "$RESPONSE" | grep -oE '"id":[0-9]+' | grep -oE '[0-9]+' | head -1)
    test_result 0 "POST with small payload works (ID: $TODO_ID)"
else
    test_result 1 "POST failed - Response: ${RESPONSE:0:100}"
    TODO_ID=""
fi

echo -n "3. POST /api/todos (larger payload)... "
RESPONSE=$(curl -s -X POST \
    --connect-timeout 5 \
    -H "Content-Type: application/json" \
    -d '{"text":"This is a longer test TODO item to verify body parsing"}' \
    "$BASE_URL/api/todos" 2>&1)
    
if echo "$RESPONSE" | grep -qE "(success|id)"; then
    TODO_ID2=$(echo "$RESPONSE" | grep -oE '"id":[0-9]+' | grep -oE '[0-9]+' | head -1)
    test_result 0 "POST with larger payload works (ID: $TODO_ID2)"
else
    test_result 1 "POST failed - Response: ${RESPONSE:0:100}"
    TODO_ID2=""
fi

# Test PUT method
echo -e "\n${YELLOW}Testing PUT requests:${NC}"

if [ -n "$TODO_ID" ]; then
    echo -n "4. PUT /api/todos/$TODO_ID/toggle... "
    RESPONSE=$(curl -s -X PUT \
        --connect-timeout 5 \
        "$BASE_URL/api/todos/$TODO_ID/toggle" 2>&1)
    
    if echo "$RESPONSE" | grep -q "success"; then
        test_result 0 "PUT toggle works"
    else
        test_result 1 "PUT failed - Response: ${RESPONSE:0:100}"
    fi
    
    echo -n "5. PUT /api/todos/$TODO_ID (update text)... "
    RESPONSE=$(curl -s -X PUT \
        --connect-timeout 5 \
        -H "Content-Type: application/json" \
        -d '{"text":"Updated text"}' \
        "$BASE_URL/api/todos/$TODO_ID" 2>&1)
    
    if echo "$RESPONSE" | grep -q "success"; then
        test_result 0 "PUT update text works"
    else
        test_result 1 "PUT failed - Response: ${RESPONSE:0:100}"
    fi
else
    test_result 1 "PUT tests skipped - no TODO ID available"
fi

# Test DELETE method
echo -e "\n${YELLOW}Testing DELETE requests:${NC}"

if [ -n "$TODO_ID2" ]; then
    echo -n "6. DELETE /api/todos/$TODO_ID2... "
    RESPONSE=$(curl -s -X DELETE \
        --connect-timeout 5 \
        "$BASE_URL/api/todos/$TODO_ID2" 2>&1)
    
    if echo "$RESPONSE" | grep -q "success"; then
        test_result 0 "DELETE works"
    else
        test_result 1 "DELETE failed - Response: ${RESPONSE:0:100}"
    fi
else
    test_result 1 "DELETE test skipped - no TODO ID available"
fi

# Test with explicit Content-Length header
echo -e "\n${YELLOW}Testing with explicit headers:${NC}"

echo -n "7. POST with Content-Length header... "
JSON_DATA='{"text":"Test with headers"}'
CONTENT_LENGTH=${#JSON_DATA}
RESPONSE=$(curl -s -X POST \
    --connect-timeout 5 \
    -H "Content-Type: application/json" \
    -H "Content-Length: $CONTENT_LENGTH" \
    -d "$JSON_DATA" \
    "$BASE_URL/api/todos" 2>&1)
    
if echo "$RESPONSE" | grep -qE "(success|id)"; then
    test_result 0 "POST with explicit Content-Length works"
else
    test_result 1 "POST with headers failed - Response: ${RESPONSE:0:100}"
fi

# Summary
echo -e "\n=================================="
echo "Test Summary:"
echo -e "${GREEN}Passed: $TESTS_PASSED${NC}"
echo -e "${RED}Failed: $TESTS_FAILED${NC}"

if [ $TESTS_FAILED -eq 0 ]; then
    echo -e "\n${GREEN}All HTTP method tests passed!${NC}"
    exit 0
else
    echo -e "\n${RED}Some tests failed${NC}"
    exit 1
fi