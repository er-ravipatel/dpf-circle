// Resolution Management
function updateResolution() {
    const preset = document.getElementById('resPreset').value;
    const customGroup = document.getElementById('customResGroup');
    const widthInput = document.getElementById('width');
    const heightInput = document.getElementById('height');

    if (preset === 'custom') {
        customGroup.style.display = 'block';
    } else {
        customGroup.style.display = 'none';
        const [width, height] = preset.split('x');
        widthInput.value = width;
        heightInput.value = height;
    }

    updateResolutionInfo();
}

function updateResolutionInfo() {
    const width = parseInt(document.getElementById('width').value) || 800;
    const height = parseInt(document.getElementById('height').value) || 480;
    const infoEl = document.getElementById('resolutionInfo');
    const warningEl = document.getElementById('resolutionWarning');

    // Calculate aspect ratio
    const gcd = (a, b) => b === 0 ? a : gcd(b, a % b);
    const divisor = gcd(width, height);
    const aspectW = width / divisor;
    const aspectH = height / divisor;

    // Calculate memory usage (width * height * 4 bytes)
    const memoryBytes = width * height * 4;
    const memoryMB = (memoryBytes / (1024 * 1024)).toFixed(1);

    // Update info
    infoEl.textContent = `Aspect Ratio: ${aspectW}:${aspectH} | Memory: ~${memoryMB} MB`;

    // Validation warnings
    warningEl.style.display = 'none';
    warningEl.textContent = '';

    if (width < 320 || height < 240) {
        warningEl.style.display = 'block';
        warningEl.textContent = '⚠️ Resolution too small. Minimum: 320x240';
    } else if (width > 1920 || height > 1080) {
        warningEl.style.display = 'block';
        warningEl.textContent = '⚠️ Resolution too large. Maximum: 1920x1080 (Pi Zero 2 W limit)';
    } else if (memoryBytes > 10 * 1024 * 1024) {
        warningEl.style.display = 'block';
        warningEl.textContent = '⚠️ High memory usage. May cause performance issues.';
    }

    // Check for unusual aspect ratios
    const commonRatios = [
        { w: 16, h: 9 }, { w: 16, h: 10 }, { w: 4, h: 3 },
        { w: 5, h: 4 }, { w: 21, h: 9 }, { w: 3, h: 2 }
    ];
    const isCommon = commonRatios.some(r => r.w === aspectW && r.h === aspectH);

    if (!isCommon && !warningEl.textContent) {
        warningEl.style.display = 'block';
        warningEl.textContent = `ℹ️ Unusual aspect ratio (${aspectW}:${aspectH}). Images may be stretched.`;
        warningEl.style.color = '#ffa500';
    }
}

function validateForm() {
    const width = parseInt(document.getElementById('width').value);
    const height = parseInt(document.getElementById('height').value);

    // Validate resolution bounds
    if (width < 320 || width > 1920) {
        alert('Width must be between 320 and 1920 pixels.');
        return false;
    }

    if (height < 240 || height > 1080) {
        alert('Height must be between 240 and 1080 pixels.');
        return false;
    }

    // Warn about large resolutions
    const memoryMB = (width * height * 4) / (1024 * 1024);
    if (memoryMB > 8) {
        return confirm(`This resolution will use ${memoryMB.toFixed(1)} MB of memory. Continue?`);
    }

    return true;
}

// Add event listeners when custom resolution is shown
document.addEventListener('DOMContentLoaded', function () {
    const widthInput = document.getElementById('width');
    const heightInput = document.getElementById('height');

    if (widthInput && heightInput) {
        widthInput.addEventListener('input', updateResolutionInfo);
        heightInput.addEventListener('input', updateResolutionInfo);
        updateResolutionInfo();
    }
});

// Auto-Detect Display
async function autoDetectDisplay() {
    const statusEl = document.getElementById('detectStatus');
    const widthInput = document.getElementById('width');
    const heightInput = document.getElementById('height');
    const presetSelect = document.getElementById('resPreset');

    statusEl.textContent = 'Detecting display...';
    statusEl.style.color = '#666';

    try {
        const res = await fetch('/api/detect_display');
        const data = await res.json();

        if (data.success && data.preferred) {
            const width = data.preferred.width;
            const height = data.preferred.height;

            // Check if it matches a preset
            const presetValue = `${width}x${height}`;
            let foundPreset = false;

            for (let option of presetSelect.options) {
                if (option.value === presetValue) {
                    presetSelect.value = presetValue;
                    foundPreset = true;
                    break;
                }
            }

            if (!foundPreset) {
                // Use custom
                presetSelect.value = 'custom';
                widthInput.value = width;
                heightInput.value = height;
                document.getElementById('customResGroup').style.display = 'block';
            }

            updateResolution();
            statusEl.textContent = `✓ Detected: ${width}x${height}`;
            statusEl.style.color = '#4caf50';
        } else {
            statusEl.textContent = '⚠️ Auto-detection failed. Using fallback presets.';
            statusEl.style.color = '#ff9800';
        }
    } catch (e) {
        statusEl.textContent = '❌ Detection error. Please select manually.';
        statusEl.style.color = '#f44336';
        console.error(e);
    }
}

// Photo Gallery Functions
function reboot() {
    if (confirm("Are you sure you want to reboot?")) {
        fetch('/save', { method: 'POST', body: 'reboot=true' });
        alert("Rebooting... Please wait 30 seconds then refresh.");
    }
}

async function loadGallery() {
    const gallery = document.getElementById('gallery');
    if (!gallery) return;

    gallery.innerHTML = '<p>Loading...</p>';

    try {
        const res = await fetch('/api/photos');
        const files = await res.json();

        gallery.innerHTML = '';
        if (files.length === 0) {
            gallery.innerHTML = '<p>No photos found. Upload some!</p>';
            return;
        }

        files.forEach(file => {
            const div = document.createElement('div');
            div.className = 'photo-card';
            div.innerHTML = `
                <img src="/photos/${file}" loading="lazy">
                <button class="delete-btn" onclick="deletePhoto('${file}')">×</button>
            `;
            gallery.appendChild(div);
        });
    } catch (e) {
        gallery.innerHTML = '<p>Error loading photos.</p>';
        console.error(e);
    }
}

async function uploadPhotos() {
    const input = document.getElementById('fileInput');
    const btn = document.getElementById('uploadBtn');
    const progress = document.getElementById('progress');

    if (input.files.length === 0) return;

    btn.disabled = true;
    progress.textContent = 'Uploading...';

    for (let file of input.files) {
        const formData = new FormData();
        formData.append('file', file);

        try {
            await fetch('/api/upload', {
                method: 'POST',
                body: formData
            });
            progress.textContent = `Uploaded ${file.name}`;
        } catch (e) {
            progress.textContent = `Error uploading ${file.name}`;
        }
    }

    progress.textContent = 'Upload Complete!';
    btn.disabled = false;
    input.value = '';
    loadGallery();
}

async function deletePhoto(filename) {
    if (!confirm(`Delete ${filename}?`)) return;

    try {
        await fetch('/api/delete', {
            method: 'POST',
            body: `filename=${filename}`
        });
        loadGallery();
    } catch (e) {
        alert("Failed to delete");
    }
}
