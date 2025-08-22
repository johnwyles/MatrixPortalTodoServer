#!/bin/bash

# Basic connectivity test for MatrixPortal TODO Server
# Usage: ./test_basic_connectivity.sh [IP_ADDRESS]

IP="${1:-192.168.1.100}"
BASE_URL="http://$IP"

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

echo "Testing connectivity to $BASE_URL"
echo "================================"

# Test 1: Basic ping (non-interactive)
echo -n "1. Testing network ping... "
ping -c 1 -W 2 "$IP" > /dev/null 2>&1
if [ $? -eq 0 ]; then
    echo -e "${GREEN}✓ Host is reachable${NC}"
else
    echo -e "${RED}✗ Host unreachable${NC}"
    exit 1
fi

# Test 2: HTTP GET /
echo -n "2. Testing HTTP GET /... "
HTTP_CODE=$(curl -s -o /dev/null -w "%{http_code}" --connect-timeout 5 "$BASE_URL/")
if [ "$HTTP_CODE" = "200" ]; then
    echo -e "${GREEN}✓ Got 200 OK${NC}"
else
    echo -e "${RED}✗ Got HTTP $HTTP_CODE${NC}"
    exit 1
fi

# Test 3: Check HTML content
echo -n "3. Testing HTML content... "
CONTENT=$(curl -s --connect-timeout 5 "$BASE_URL/")
if echo "$CONTENT" | grep -q "MatrixPortal TODO"; then
    echo -e "${GREEN}✓ Valid HTML page${NC}"
else
    echo -e "${RED}✗ Invalid or missing HTML${NC}"
    exit 1
fi

# Test 4: API endpoint reachable
echo -n "4. Testing API endpoint... "
API_RESPONSE=$(curl -s --connect-timeout 5 "$BASE_URL/api/todos")
if echo "$API_RESPONSE" | grep -q "todos"; then
    echo -e "${GREEN}✓ API responds with JSON${NC}"
else
    echo -e "${RED}✗ API not responding correctly${NC}"
    echo "Response: $API_RESPONSE"
    exit 1
fi

echo -e "\n${GREEN}All connectivity tests passed!${NC}"
exit 0