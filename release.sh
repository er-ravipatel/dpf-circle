#!/bin/bash

# Digital Photo Frame - Release Script
# Creates a new version and publishes to GitHub Releases

set -e

echo "🚀 DPF Release Script"
echo "===================="
echo ""

# Check if gh CLI is installed
if ! command -v gh &> /dev/null; then
    echo "❌ GitHub CLI (gh) is not installed!"
    echo "Install from: https://cli.github.com/"
    exit 1
fi

# Check if we're in a git repo
if [ ! -d .git ]; then
    echo "❌ Not in a git repository!"
    exit 1
fi

# Get current version
CURRENT_VERSION=$(grep "#define CURRENT_VERSION" src/update/update_manager.h | cut -d'"' -f2)
echo "Current version: $CURRENT_VERSION"
echo ""

# Get new version from user
read -p "Enter new version (e.g., 1.1.0): " NEW_VERSION

if [ -z "$NEW_VERSION" ]; then
    echo "❌ Version cannot be empty!"
    exit 1
fi

echo ""
echo "📝 Release Summary"
echo "=================="
echo "Current: $CURRENT_VERSION"
echo "New:     $NEW_VERSION"
echo ""

read -p "Continue? (y/n): " CONFIRM
if [ "$CONFIRM" != "y" ]; then
    echo "Cancelled."
    exit 0
fi

echo ""
echo "1️⃣  Updating version in code..."
sed -i "s/#define CURRENT_VERSION \".*\"/#define CURRENT_VERSION \"$NEW_VERSION\"/" src/update/update_manager.h
echo "✅ Version updated"

echo ""
echo "2️⃣  Building kernel..."
make clean > /dev/null 2>&1
make

if [ ! -f kernel8.img ]; then
    echo "❌ Build failed! kernel8.img not found!"
    exit 1
fi

KERNEL_SIZE=$(du -h kernel8.img | cut -f1)
echo "✅ Build complete (Size: $KERNEL_SIZE)"

echo ""
echo "3️⃣  Committing changes..."
git add .
git commit -m "Release v$NEW_VERSION" || echo "No changes to commit"
echo "✅ Changes committed"

echo ""
echo "4️⃣  Creating git tag..."
git tag "v$NEW_VERSION"
echo "✅ Tag created: v$NEW_VERSION"

echo ""
echo "5️⃣  Pushing to GitHub..."
git push origin main
git push origin "v$NEW_VERSION"
echo "✅ Pushed to GitHub"

echo ""
echo "6️⃣  Creating GitHub release..."

# Get release notes
read -p "Enter release notes (or press Enter for auto-generated): " NOTES

if [ -z "$NOTES" ]; then
    gh release create "v$NEW_VERSION" kernel8.img \
      --title "Version $NEW_VERSION" \
      --generate-notes
else
    gh release create "v$NEW_VERSION" kernel8.img \
      --title "Version $NEW_VERSION" \
      --notes "$NOTES"
fi

echo "✅ Release published!"

# Get repo info
REPO_URL=$(git config --get remote.origin.url | sed 's/.*github.com[:/]\(.*\)\.git/\1/')
UPDATE_URL="https://github.com/$REPO_URL/releases/latest/download/kernel8.img"

echo ""
echo "🎉 Release Complete!"
echo "===================="
echo "Version:    v$NEW_VERSION"
echo "Size:       $KERNEL_SIZE"
echo "Update URL: $UPDATE_URL"
echo ""
echo "Devices can now update to v$NEW_VERSION! 🚀"
