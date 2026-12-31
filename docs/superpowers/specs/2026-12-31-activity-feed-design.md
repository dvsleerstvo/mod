# DV activity feed

Open the site's latest records on demand from a native button above the trophy in DV List. Only the feed is in scope. No background requests, notifications, or site changes.

## Approaches

A flat list needs fewer controls but recent PC clears can crowd out mobile records. The selected approach uses the site's independent device and result filters before the 20-event limit. Use the existing v3 activity-feed endpoint, not a reconstruction from player profiles.

## Behavior

GD 2.2091, Geode 6.1.0, native RU/EN popup, 1.02 press scale. Start on all devices and all records. Show up to 20 newest events in API order. Offer Все / ПК / Мобайл and Все / 100% / Прогресс. Show player, level, percent, device and DD.MM date. Tapping the name opens the DV player, tapping the level opens its DV card; use the event's device in both. Return to the same feed position and filters. Closing the feed restores DV List.

Show loading, empty and retry states. Replace pending loads on filter changes. Cancel callbacks on close. A failed response must not appear as an empty result.
