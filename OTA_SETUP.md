# GitHub Releases OTA Setup Guide

## Initial Setup

### 1. Update the Default URL

Edit `src/update/update_manager.h` and replace `youruser` with your GitHub username:

```cpp
#define UPDATE_URL_DEFAULT "https://github.com/YOUR_GITHUB_USERNAME/dpf-circle/releases/latest/download/kernel8.img"
```

For example:
```cpp
#define UPDATE_URL_DEFAULT "https://github.com/johndoe/dpf-circle/releases/latest/download/kernel8.img"
```

---

## Creating Your First Release

### Step 1: Build the Kernel
```bash
cd dpf-circle
make clean
make
```

This creates `kernel8.img` in the root directory.

### Step 2: Commit Your Code
```bash
git add .
git commit -m "Version 1.0.0 - Initial release"
git push origin main
```

### Step 3: Create a Git Tag
```bash
git tag v1.0.0
git push origin v1.0.0
```

### Step 4: Create GitHub Release

**Option A: Via GitHub Web Interface** (Easiest)
1. Go to your repository on GitHub
2. Click "Releases" (right sidebar)
3. Click "Create a new release"
4. Fill in:
   - **Tag**: Select `v1.0.0`
   - **Title**: `Version 1.0.0`
   - **Description**: 
     ```
     Initial release of Digital Photo Frame
     
     Features:
     - Configurable screen resolution
     - Web-based setup
     - OTA updates
     - Photo slideshow with Ken Burns effect
     ```
5. **Upload `kernel8.img`** (drag and drop or click to browse)
6. Click "Publish release"

**Option B: Via GitHub CLI** (Faster)
```bash
# Install GitHub CLI if you haven't
# https://cli.github.com/

# Create release and upload kernel8.img
gh release create v1.0.0 kernel8.img \
  --title "Version 1.0.0" \
  --notes "Initial release with OTA support"
```

---

## Updating to a New Version

### Quick Update Script

Save this as `release.sh` in your project root:

```bash
#!/bin/bash

# Get version from user
read -p "Enter new version (e.g., 1.1.0): " VERSION

# Update version in code
echo "Updating version in code..."
sed -i "s/#define CURRENT_VERSION \".*\"/#define CURRENT_VERSION \"$VERSION\"/" src/update/update_manager.h

# Build
echo "Building kernel..."
make clean
make

if [ ! -f kernel8.img ]; then
    echo "Error: kernel8.img not found!"
    exit 1
fi

# Commit
echo "Committing changes..."
git add .
git commit -m "Version $VERSION"

# Tag
echo "Creating tag..."
git tag "v$VERSION"

# Push
echo "Pushing to GitHub..."
git push origin main
git push origin "v$VERSION"

# Create release
echo "Creating GitHub release..."
gh release create "v$VERSION" kernel8.img \
  --title "Version $VERSION" \
  --notes "Release $VERSION" \
  --generate-notes

echo "✅ Release v$VERSION published!"
echo "Update URL: https://github.com/$(git config --get remote.origin.url | sed 's/.*github.com[:/]\(.*\)\.git/\1/')/releases/latest/download/kernel8.img"
```

Make it executable:
```bash
chmod +x release.sh
```

### Usage:
```bash
./release.sh
# Enter version: 1.1.0
# Script will build, tag, and release automatically!
```

---

## Manual Release Process

If you prefer manual control:

```bash
# 1. Update version in code
vim src/update/update_manager.h
# Change CURRENT_VERSION to "1.1.0"

# 2. Build
make clean && make

# 3. Commit and tag
git add .
git commit -m "Version 1.1.0 - Bug fixes"
git tag v1.1.0
git push origin main --tags

# 4. Create release on GitHub
# - Go to Releases → New Release
# - Select tag v1.1.0
# - Upload kernel8.img
# - Publish
```

---

## Testing the Update

### On Your Device:

1. **Access Settings Page**:
   - Open `http://dpf.local/settings.html`

2. **Check for Updates**:
   - Click "Check for Updates"
   - Should show "Update Available"

3. **Download Update**:
   - Click "Download Update"
   - Wait for download (progress shown)

4. **Install Update**:
   - Click "Install Update & Reboot"
   - Device will reboot automatically

5. **Verify**:
   - After reboot, check version in settings
   - Should show new version

---

## Troubleshooting

### Update URL Not Working?

Check the URL format:
```
https://github.com/USERNAME/REPO/releases/latest/download/kernel8.img
```

Test in browser - should download the file.

### Device Can't Download?

1. Check internet connection
2. Verify GitHub is accessible from device
3. Check URL is correct in `update_manager.h`
4. Look at device logs (UART)

### Update Fails to Install?

1. Check SD card has free space
2. Verify downloaded file is valid
3. Check logs for errors
4. Try downloading again

---

## Best Practices

### Version Numbering:
- Use semantic versioning: `MAJOR.MINOR.PATCH`
- Example: `1.0.0` → `1.0.1` (patch) → `1.1.0` (minor) → `2.0.0` (major)

### Release Notes:
Always include:
- What's new
- Bug fixes
- Known issues
- Breaking changes (if any)

### Testing:
Before releasing:
1. Test build on actual hardware
2. Verify all features work
3. Test update process on test device
4. Check rollback works

---

## GitHub Actions (Optional Automation)

Create `.github/workflows/release.yml`:

```yaml
name: Build and Release

on:
  push:
    tags:
      - 'v*'

jobs:
  build:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v3
      
      - name: Setup Build Environment
        run: |
          # Install Circle dependencies
          # This depends on your build setup
          
      - name: Build Kernel
        run: |
          make clean
          make
          
      - name: Create Release
        uses: softprops/action-gh-release@v1
        with:
          files: kernel8.img
          generate_release_notes: true
        env:
          GITHUB_TOKEN: ${{ secrets.GITHUB_TOKEN }}
```

With this, just push a tag and GitHub will build and release automatically!

---

## Summary

**Setup Once:**
1. Update `UPDATE_URL_DEFAULT` with your GitHub username
2. Build and create first release

**For Each Update:**
1. Update version in code
2. Build: `make clean && make`
3. Tag: `git tag v1.x.x && git push --tags`
4. Create GitHub release with `kernel8.img`

**Users Update:**
1. Open settings page
2. Click "Check for Updates"
3. Click "Download" then "Install"
4. Device reboots with new version

That's it! Simple, free, and reliable! 🚀
