document.addEventListener("DOMContentLoaded", () => {
  document.querySelectorAll("form").forEach((form) => {
    form.addEventListener("submit", () => {
      const button = form.querySelector('button[type="submit"], button:not([type])');
      if (!button || !form.reportValidity()) return;
      button.disabled = true;
      button.dataset.originalText = button.textContent;
      button.textContent = "Please wait...";
    });
  });

  document.querySelectorAll(".flash").forEach((message) => {
    window.setTimeout(() => {
      message.classList.add("flash-dismissed");
      message.addEventListener("transitionend", () => message.remove(), { once: true });
    }, 7000);
  });

  const balanceToggle = document.getElementById("balance-toggle");
  const balanceValue = document.getElementById("balance-value");
  if (balanceToggle && balanceValue) {
    balanceToggle.addEventListener("click", () => {
      const isHidden = balanceToggle.getAttribute("aria-pressed") !== "true";
      balanceValue.textContent = isHidden ? "******" : balanceValue.dataset.visibleValue;
      balanceToggle.setAttribute("aria-pressed", String(isHidden));
      balanceToggle.setAttribute("aria-label", isHidden ? "Show balance" : "Hide balance");
      balanceToggle.setAttribute("title", isHidden ? "Show balance" : "Hide balance");
      balanceToggle.classList.toggle("is-hidden", isHidden);
    });
  }
  const timer = document.getElementById("session-timer");
  if (timer) {
    const startedAtKey = "mobileMoneySessionStartedAt";
    let startedAt = Number(sessionStorage.getItem(startedAtKey));
    if (!startedAt) {
      startedAt = Date.now();
      sessionStorage.setItem(startedAtKey, String(startedAt));
    }

    const renderElapsedTime = () => {
      const totalSeconds = Math.floor((Date.now() - startedAt) / 1000);
      const hours = String(Math.floor(totalSeconds / 3600)).padStart(2, "0");
      const minutes = String(Math.floor((totalSeconds % 3600) / 60)).padStart(2, "0");
      const seconds = String(totalSeconds % 60).padStart(2, "0");
      timer.textContent = `${hours}:${minutes}:${seconds}`;
    };

    renderElapsedTime();
    window.setInterval(renderElapsedTime, 1000);
    document.querySelector(".logout-link")?.addEventListener("click", () => {
      sessionStorage.removeItem(startedAtKey);
    });
  }
});
