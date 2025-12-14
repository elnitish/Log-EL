#!/bin/bash

# Quick Start Script for Logel Dashboard
# This script helps you get the dashboard running quickly

set -e

echo "🚀 Logel Dashboard Quick Start"
echo "================================"
echo ""

# Check if .env exists
if [ ! -f .env ]; then
    echo "⚠️  No .env file found. Creating from .env.example..."
    cp .env.example .env
    echo "✅ Created .env file"
    echo "⚠️  IMPORTANT: Edit .env and set your passwords and secrets!"
    echo ""
fi

# Check if node_modules exists
if [ ! -d node_modules ]; then
    echo "📦 Installing dependencies..."
    npm install
    echo "✅ Dependencies installed"
    echo ""
fi

# Check if build exists
if [ ! -f public/assets/index-*.js ]; then
    echo "🔨 Building dashboard..."
    npm run build
    echo "✅ Dashboard built"
    echo ""
fi

echo "✨ Starting Logel Dashboard Server..."
echo ""
echo "📍 Dashboard will be available at: http://127.0.0.1:2345"
echo "🔐 Login with credentials from .env file"
echo ""
echo "Press Ctrl+C to stop the server"
echo ""

# Start the server
npm run server
