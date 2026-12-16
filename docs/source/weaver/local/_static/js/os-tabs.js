(() => {
	const platform = [
		navigator.userAgentData?.platform,
		navigator.platform,
		navigator.userAgent,
	].filter(Boolean).join(" ").toLowerCase();

	let operatingSystem = "Windows";
	if (platform.includes("mac") || platform.includes("darwin")) {
		operatingSystem = "macOS";
	} else if (platform.includes("linux")) {
		operatingSystem = "Linux";
	} else if (platform.includes("windows")) {
		operatingSystem = "Windows";
	}

	const selectOperatingSystemTabs = () => {
		document.querySelectorAll(".sd-tab-set").forEach((tabSet) => {
			const labels = Array.from(tabSet.querySelectorAll(".sd-tab-label"))
				.filter((label) => label.closest(".sd-tab-set") === tabSet);
			const matchingLabel = labels.find((label) =>
				label.textContent.trim().toLowerCase() === operatingSystem.toLowerCase())
				|| labels.find((label) => label.textContent.trim().toLowerCase() === "windows");

			if (!matchingLabel) {
				return;
			}

			const input = document.getElementById(matchingLabel.htmlFor);
			if (!input || input.type !== "radio" || !tabSet.contains(input)) {
				return;
			}

			input.checked = true;
			input.dispatchEvent(new Event("change", { bubbles: true }));
		});
	};

	if (document.readyState === "loading") {
		document.addEventListener("DOMContentLoaded", selectOperatingSystemTabs, { once: true });
	} else {
		selectOperatingSystemTabs();
	}
})();