# syntax=docker/dockerfile:1.7
# Commit image for the cpp-sort fuzz harnesses: the org base + the repo, built by mayhem/build.sh.
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

# Upstream's tests/ (Catch2 3.x + RapidCheck) fetch both with CMake FetchContent. They are pre-fetched
# here from the same pinned commits tests/CMakeLists.txt names, so mayhem/build.sh builds the real suite
# offline (SPEC §6.2 item 19). Sources only: the suite builds them out of tree under /mayhem.
USER root
ARG CATCH2_VER=3.16.1
ARG CATCH2_SHA=08092139210881f01a34e60c5f2fd6afa0ea4024
ARG RAPIDCHECK_VER=ff6af6fc
ARG RAPIDCHECK_SHA=ff6af6fc683159deb51c543b065eba14dfcf329b
RUN set -e; \
    fetch() { d=/opt/toolchains/deps/$1/src; mkdir -p "$d"; cd "$d"; git init -q .; \
      git fetch -q --depth 1 "$2" "$3"; git checkout -q FETCH_HEAD; \
      [ "$(git rev-parse HEAD)" = "$3" ]; rm -rf .git; }; \
    fetch catch2-${CATCH2_VER} https://github.com/catchorg/Catch2 ${CATCH2_SHA}; \
    fetch rapidcheck-${RAPIDCHECK_VER} https://github.com/emil-e/rapidcheck ${RAPIDCHECK_SHA}; \
    chmod -R a+rX /opt/toolchains/deps
USER mayhem

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
