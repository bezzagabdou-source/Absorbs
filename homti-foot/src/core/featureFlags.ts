/** Feature flags gating optional online/cloud features so offline mode never breaks. */
export const FEATURE_FLAGS = {
  enableFirebaseLeaderboard: false,
  enableWebRTCMultiplayer: false,
  enableLocalSplitControls: true,
  enableAzanAmbienceOption: true,
  enableReplayExport: true,
} as const;
