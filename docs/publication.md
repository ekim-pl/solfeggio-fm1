# SOL-1 publication

## Stable releases from tags

Push a new tag in the form `vX.Y.Z` from a commit that includes the [release workflow](../.github/workflows/release.yml). Each component must be between 0 and 99 without leading zeros because the build encodes the version in the FM-1 identity. The workflow reuses the `CORE_DEPLOY_KEY` secret and builds the exact Core and platform revisions pinned by the tag.

GitHub publishes a stable release with the versioned FWSC, SHA-256 file and licence notices after all three assets are uploaded. The [mutant.cloud action](https://github.com/konsumer/mutantcloud#for-makers-update-your-listing-from-ci) uses GitHub OIDC to create the SOL-1 listing on the first successful run and sync releases after that. [Awesome FM-1](https://github.com/ekim-pl/awesome-fm1#third-party-discovery-catalog) imports eligible packages from mutant.cloud at 03:17, 11:17 and 19:17 UTC. Its reviewed SOL-1 recommendation follows the catalog's own review process.

The Firmware Hub's [closed-source link card](https://thefirmwarehub.com/submit/) needs one manual submission and approval while Core is private. The card's [installation page](https://ekim-pl.github.io/solfeggio-fm1/#firmware) points to the latest stable GitHub release. The Pages workflow deploys that link when the site change lands on `main`.

## SOL-1 0.3.5 listing drafts

Prepared 2026-12-26. No submission made. Publish the README and site changes together and check the installation link before submitting. The public application is MPL-2.0. Building it requires the private Core submodule.

### The Firmware Hub

Use the [FM-1 submission form](https://thefirmwarehub.com/submit/) with **Closed source – a link to my own page** and **Free**. The hub reviews the listing manually. Include the picture URL in the optional note so the reviewer can use the Big Screen capture. Enter the maker's contact email privately.

| Field | Value |
| --- | --- |
| Name | SOL-1 |
| Author | ekim-pl |
| Where players get it | https://ekim-pl.github.io/solfeggio-fm1/#firmware |
| One line | Mix nine tones with rain, wind and fire, play microtonal keys and sequence six drum voices on the FM-1. |
| Picture for the reviewer | https://ekim-pl.github.io/solfeggio-fm1/images/sol-1-tfh.png |
| Optional note | Please use https://ekim-pl.github.io/solfeggio-fm1/images/sol-1-tfh.png for the card. Built on fm1-base. The application is public and the Core dependency is private. Stable 0.3.5 passed emulated USB display tests. Big Screen and USB audio were checked on hardware with 0.3.5-dev. |

The [card metadata](../fmhub.json) is staged for a possible future open-source listing. The link form uses its own fields. Before requesting one-click installation, make the complete build source public with permission, review sound and bank rights, and document real installs from V15 and another firmware plus a successful switch away. Record device, versions, save/reload and recovery results in [validation](validation.md). Add the hub's actual ownership code only when issued.

### mutant.cloud

To edit the listing created by CI, sign in with the GitHub account that manages the repository. For a manual submission, [check for an existing listing first](https://mutant.cloud/). Set Picture URL explicitly to the wave artwork below to override any imported screenshot. Confirm maker permission only as the maker or an authorized representative.

| Field | Value |
| --- | --- |
| Kind / device | Firmware / FM1 |
| Name / repo | SOL-1 / ekim-pl/solfeggio-fm1 |
| Author / link | ekim-pl / https://github.com/ekim-pl |
| Description | Mix nine tones with rain, wind and a crackling fire. Play microtonal keys over a six-voice drum pattern, automate changes across 64 steps and save scenes on the FM-1. Connect Solfeggio Studio over USB MIDI to edit scenes and back up your bank. |
| Main tag / additional tags | synth / drums, generative, midi |
| Homepage | https://ekim-pl.github.io/solfeggio-fm1/ |
| Built on | fm1-base |
| Newer FM-1s | Read from the package |
| License | MPL-2.0 (app), private Core |
| Picture URL | https://ekim-pl.github.io/solfeggio-fm1/images/sol-1-mutant.png |
| Beta / experimental | Check pending stable hardware validation |
| Try in the emulator | Off until the hosted emulator is verified |

Check Versions after import. Only add the following if missing.

- [0.3.5 release](https://github.com/ekim-pl/solfeggio-fm1/releases/tag/v0.3.5)
- https://github.com/ekim-pl/solfeggio-fm1/releases/download/v0.3.5/sol-1-0.3.5.fwsc
- SHA-256 `79e5c2b1b579476bd89fd35cac2546c613bfe813b6c201c242811060b7fb2734`
- Product `FM-1_529000305`, short handshake `FM-1_529`

Before first submission, refresh both catalog checks from the repository root after building 0.3.5 with `make release` in a dedicated release checkout. The checker reads both the versioned FWSC and the matching unversioned sol-1.bin. After listing, the project's own ID will also match.

```sh
for host in thefirmwarehub.com mutant.cloud; do
  curl -fsSL "https://$host/catalog.json" -o "app/build/$host.json" &&
    python3 -B tools/check_package.py --release 0.3.5 --catalog "app/build/$host.json" || exit 1
done
```
