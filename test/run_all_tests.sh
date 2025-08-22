#!/bin/bash

# Master test runner for MatrixPortal TODO Server
# Usage: ./run_all_tests.sh [IP_ADDRESS]

IP="${1:-192.168.1.100}"

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
NC='\033[0m'

# Make all test scripts executable
chmod +x *.sh *.py 2>/dev/null

echo -e "${CYAN}╔════════════════════════════════════════╗${NC}"
echo -e "${CYAN}║  MatrixPortal TODO Server Test Suite   ║${NC}"
echo -e "${CYAN}╚════════════════════════════════════════╝${NC}"
echo ""
echo -e "${YELLOW}Server IP: $IP${NC}"
echo -e "${YELLOW}Time: $(date)${NC}"
echo ""

TOTAL_PASSED=0
TOTAL_FAILED=0
FAILED_TESTS=""

run_test() {
    local test_name="$1"
    local test_script="$2"
    
    echo -e "${BLUE}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
    echo -e "${BLUE}Running: $test_name${NC}"
    echo -e "${BLUE}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
    
    if [ -f "$test_script" ]; then
        if bash "$test_script" "$IP"; then
            echo -e "${GREEN}✓ $test_name PASSED${NC}\n"
            TOTAL_PASSED=$((TOTAL_PASSED + 1))
        else
            echo -e "${RED}✗ $test_name FAILED${NC}\n"
            TOTAL_FAILED=$((TOTAL_FAILED + 1))
            FAILED_TESTS="${FAILED_TESTS}\n  - $test_name"
        fi
    else
        echo -e "${YELLOW}⚠ Test script not found: $test_script${NC}\n"
    fi
}

# Run all tests
run_test "Basic Connectivity" "./test_basic_connectivity.sh"
run_test "HTTP Methods" "./test_http_methods.sh"
run_test "API Endpoints" "./test_api_endpoints.sh"

# Python debug test (if Python available)
if command -v python3 &> /dev/null; then
    echo -e "${BLUE}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
    echo -e "${BLUE}Running: Raw HTTP Debug Test${NC}"
    echo -e "${BLUE}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
    
    if python3 debug_http.py "$IP" get > /tmp/debug_http.log 2>&1; then
        if grep -q "200 OK" /tmp/debug_http.log; then
            echo -e "${GREEN}✓ Raw HTTP requests working${NC}\n"
            TOTAL_PASSED=$((TOTAL_PASSED + 1))
        else
            echo -e "${RED}✗ Raw HTTP requests failing${NC}"
            echo "Check /tmp/debug_http.log for details\n"
            TOTAL_FAILED=$((TOTAL_FAILED + 1))
            FAILED_TESTS="${FAILED_TESTS}\n  - Raw HTTP Debug"
        fi
    else
        echo -e "${RED}✗ Python debug script failed${NC}\n"
        TOTAL_FAILED=$((TOTAL_FAILED + 1))
        FAILED_TESTS="${FAILED_TESTS}\n  - Raw HTTP Debug"
    fi
fi

# Summary
echo -e "${CYAN}╔════════════════════════════════════════╗${NC}"
echo -e "${CYAN}║            TEST SUMMARY                ║${NC}"
echo -e "${CYAN}╚════════════════════════════════════════╝${NC}"
echo ""
echo -e "Total Tests Run: $((TOTAL_PASSED + TOTAL_FAILED))"
echo -e "${GREEN}Passed: $TOTAL_PASSED${NC}"
echo -e "${RED}Failed: $TOTAL_FAILED${NC}"

if [ $TOTAL_FAILED -gt 0 ]; then
    echo -e "\n${RED}Failed Tests:${NC}$FAILED_TESTS"
    echo -e "\n${RED}❌ TEST SUITE FAILED${NC}"
    
    # Provide debugging hints
    echo -e "\n${YELLOW}Debugging Hints:${NC}"
    echo "1. Check if server is running: ping $IP"
    echo "2. Test raw HTTP: python3 debug_http.py $IP get"
    echo "3. Check server logs via serial monitor"
    echo "4. Try manual curl: curl -v http://$IP/api/todos"
    
    exit 1
else
    echo -e "\n${GREEN}✅ ALL TESTS PASSED!${NC}"
    exit 0
fi