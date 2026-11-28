# Frontend Agent Guidelines - LifePilot

## Overview
This directory contains agent-specific configuration and guidelines for the LifePilot frontend development. Following the project instructions from AGENTS.md, this setup ensures consistent, beginner-friendly frontend development with step-by-step explanations.

## Stack Configuration
- **Primary Language**: JavaScript (ES6+)
- **Styling**: CSS3 with custom properties (variables)
- **Framework**: Vanilla JS (no build step required for initial phases)
- **Responsive Breakpoints**: 
  - Mobile: < 640px
  - Tablet: 640px - 1024px
  - Desktop: > 1024px

## Code Conventions
- **Dark Navy Theme**: Primary color `#1b2a4a`, accent `#3498db`
- **File Naming**: kebab-case for CSS/JS files
- **Component Structure**: 
  - Presentational components in `components/`
  - State management in `app.js`
  - Page-specific logic in separate files under `pages/`
- **Commenting**: Step-by-step in simple Tanglish (as per mentoring guidelines)
- **No Hardcoded Secrets**: All API endpoints from environment variables

## Folder Structure (frontend/)
```
frontend/
├── index.html           # Main HTML entry point
├── assets/
│   ├── style.css        # Global styles, variables, responsive
│   ├── app.js           # Application initialization, routing
│   └── components/      # Reusable UI components
│       ├── sidebar.js
│       ├── card-progress.js
│       ├── chart-analytics.js
│       └── form-daily.js
└── pages/
    ├── login.html
    ├── register.html
    ├── dashboard.html
    ├── tasks.html
    ├── daily.html
    ├── profile.html
    └── analytics.html
```

## Key Directives (From AGENTS.md)
1. **Explain step by step in simple Tanglish** - Every new developer should understand the code flow
2. **Give exact file names and folder locations** - Never assume setup is done without confirmation
3. **Never assume a setup step is done unless I confirm it** - Verify each directory/file exists before proceeding
4. **Validate every request** - Frontend form validation + backend API validation
5. **Users can't see other users' data** - All API calls must include user_id filtering
6. **Use prepared statements for every query** - Even in frontend-to-backend communication concepts

## Getting Started Checklist
- [ ] Verify `frontend/index.html` exists and loads
- [ ] Confirm `frontend/assets/style.css` is linked and renders dark navy theme
- [ ] Check `frontend/assets/app.js` executes without console errors
- [ ] Ensure sidebar toggles correctly on mobile/resize
- [ ] Verify progress cards display with correct initial values
- [ ] Test responsive design at three breakpoints (mobile/tablet/desktop)
- [ ] Confirm loading/empty/error states are implemented

## Common Tasks & Solutions

### Adding a New Dashboard Card
1. Add HTML structure in the relevant page file (`dashboard.html`)
2. Add CSS styles to `style.css` (`.card` class variants)
3. Add JavaScript logic to `app.js` or create component in `components/`
4. Update progress calculation if card involves metrics

### Form Validation (Example: Daily Tracking)
1. HTML: Add `required` attributes and input types
2. CSS: Style `:invalid` states, show error messages
3. JS: Add `addEventListener('submit', ...)` with preventDefault
4. API: Frontend sends data, backend validates with prepared statements

### Route Protection (Simulated)
Since this is vanilla JS without a router framework:
- Check `authToken` in localStorage on page load
- If no token → redirect to `/login`
- If token exists → proceed with page rendering
- All API fetches include `Authorization: Bearer <token>` header

## Tanglish Guidelines (For Mentoring)
When explaining code to a beginner:
- "First we go to the HTML file, we see the structure"
- "Then we check the CSS, we see how the navy theme looks"
- "Now we go to JavaScript, we see how the page works"
- "If something goes wrong, we check the console for errors"
- "Step by step, one thing at a time - no rushing"

## Agent Configuration
This file serves as the `.opencode` agent context for frontend development on the LifePilot project. When spawning a frontend-focused agent, this file provides:
- Stack configuration
- Code conventions
- Directory structure reference
- Security requirements
- Mentoring approach alignment

## Next Steps for Frontend Agent
1. Confirm all directory files exist per the structure above
2. Verify the dark navy theme is applied consistently
3. Test the responsive design across breakpoints
4. Ensure all API fetch patterns include user isolation
5. Validate error handling paths are covered