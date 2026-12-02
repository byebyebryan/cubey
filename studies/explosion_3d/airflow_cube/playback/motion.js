const videos = [...document.querySelectorAll("video")];
const together = document.querySelector("#together");
const status = document.querySelector("#playback-status");

function refresh() {
  const playing = videos.every(video => !video.paused);
  together.textContent = playing ? "Pause all" : "Play together";
  together.setAttribute("aria-pressed", String(playing));
}

together.addEventListener("click", async () => {
  status.textContent = "";
  if (videos.every(video => !video.paused)) {
    videos.forEach(video => video.pause());
    return;
  }
  const time = videos[0].currentTime;
  for (const video of videos) video.currentTime = time;
  try {
    await Promise.all(videos.map(video => video.play()));
  } catch {
    videos.forEach(video => video.pause());
    status.textContent = "Use the individual video controls to start playback.";
  }
});
document.querySelector("#reset").addEventListener("click", () => {
  for (const video of videos) video.currentTime = 0;
});
for (const video of videos) {
  video.addEventListener("play", refresh);
  video.addEventListener("pause", refresh);
}
document.querySelector("#together-controls").hidden = false;
